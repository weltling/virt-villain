/* SPDX-License-Identifier: Apache-2.0 */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include "rig/nested.h"

#define CHUNK 4096

static int write_all(int fd, const void *data, size_t size)
{
    const char *bytes = data;
    while (size) {
        ssize_t written = write(fd, bytes, size);
        if (written < 0 && errno == EINTR)
            continue;
        if (written <= 0)
            return -1;
        bytes += written;
        size -= (size_t)written;
    }
    return 0;
}

static int send_record(int channel, char type, const void *data, size_t size)
{
    unsigned char header[3] = {(unsigned char)type, size & 0xff, size >> 8 & 0xff};
    if (write_all(channel, header, sizeof(header)) < 0)
        return -1;
    return write_all(channel, data, size);
}

static int fail(int channel, const char *format, va_list arguments)
{
    char text[512];
    int length = vsnprintf(text, sizeof(text), format, arguments);
    if (length >= (int)sizeof(text))
        length = sizeof(text) - 1;
    if (length > 0)
        send_record(channel, RIG_NESTED_FAILURE, text, (size_t)length);
    return -1;
}

int rig_nested_fail(int channel, const char *format, ...)
{
    va_list arguments;
    write_all(channel, RIG_NESTED_MAGIC, strlen(RIG_NESTED_MAGIC));
    va_start(arguments, format);
    fail(channel, format, arguments);
    va_end(arguments);
    return -1;
}

static int report(int channel, const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    fail(channel, format, arguments);
    va_end(arguments);
    return -1;
}

/* Read a file of strings that each end with a zero byte into a NULL ended array. */
static char **read_strings(const char *directory, const char *name)
{
    char path[512];
    struct stat info;
    snprintf(path, sizeof(path), "%s/%s", directory, name);
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0 || fstat(fd, &info) < 0)
        return NULL;
    size_t size = (size_t)info.st_size, used = 0;
    char *text = calloc(1, size + 1);
    while (text && used < size) {
        ssize_t got = read(fd, text + used, size - used);
        if (got <= 0)
            break;
        used += (size_t)got;
    }
    close(fd);
    if (!text || used != size || (size && text[size - 1])) {
        errno = EINVAL;
        return NULL;
    }
    size_t count = 0;
    for (size_t i = 0; i < size; ++i)
        count += !text[i];
    char **strings = calloc(count + 1, sizeof(*strings));
    for (size_t i = 0, offset = 0; strings && i < count; ++i) {
        strings[i] = text + offset;
        offset += strlen(strings[i]) + 1;
    }
    return strings;
}

/* Start the command. status reports the errno of a failed exec and closes on success. */
static pid_t start(const struct rig_nested *nested, char **argv, char **env, const char *cwd,
                   int streams[3][2], int status)
{
    pid_t pid = fork();
    if (pid)
        return pid;
    if (dup2(streams[0][0], 0) >= 0 && dup2(streams[1][1], 1) >= 0 &&
        dup2(streams[2][1], 2) >= 0 &&
        (!nested->root || (chroot(nested->root) == 0 && chdir("/") == 0)) && chdir(cwd) == 0)
        execve(argv[0], argv, env);
    int error = errno;
    write_all(status, &error, sizeof(error));
    _exit(127);
}

/* Copy the lines with mark, so the kernel log shows what ran when. */
static void copy_to_log(int log, const char *mark, const char *text, size_t size)
{
    for (size_t start = 0, end; start < size; start = end + 1) {
        const char *newline = memchr(text + start, '\n', size - start);
        end = newline ? (size_t)(newline - text) : size;
        if (memmem(text + start, end - start, mark, strlen(mark)))
            dprintf(log, "<4>rig-nested: %.*s\n", end - start < 512 ? (int)(end - start) : 512,
                    text + start);
    }
}

/* Forward one stream. Return 0 at its end. */
static int forward(int channel, char type, int fd, int log, const char *mark)
{
    char chunk[CHUNK];
    ssize_t got = read(fd, chunk, sizeof(chunk));
    if (got < 0)
        return errno == EAGAIN || errno == EINTR;
    if (got > 0) {
        send_record(channel, type, chunk, (size_t)got);
        if (log >= 0 && type == RIG_NESTED_STDOUT)
            copy_to_log(log, mark, chunk, (size_t)got);
    }
    return got > 0;
}

static int supervise(int channel, pid_t pid, int out, int err, int log, const char *mark)
{
    struct pollfd streams[] = {{.fd = out, .events = POLLIN}, {.fd = err, .events = POLLIN}};
    const char types[] = {RIG_NESTED_STDOUT, RIG_NESTED_STDERR};
    int status = 0, running = 1;
    while (streams[0].fd >= 0 || streams[1].fd >= 0) {
        int ready = poll(streams, 2, running ? 50 : 0);
        /* Diagnostics come first, since stdout may already hold the result behind them. */
        for (int i = 1; ready > 0 && i >= 0; --i)
            if (streams[i].revents && !forward(channel, types[i], streams[i].fd, log, mark))
                streams[i].fd = -1;
        if (running && waitpid(pid, &status, WNOHANG) == pid)
            running = 0;
        else if (!running && ready <= 0)
            break; /* A process that outlives the command may hold the streams. */
    }
    if (running)
        while (waitpid(pid, &status, 0) < 0 && errno == EINTR)
            ;
    return status;
}

int rig_nested_run(const struct rig_nested *nested)
{
    int channel = nested->channel, streams[3][2], status[2], error = 0;
    write_all(channel, RIG_NESTED_MAGIC, strlen(RIG_NESTED_MAGIC));
    char **argv = read_strings(nested->job, "argv"), **env = read_strings(nested->job, "env");
    char **cwd = read_strings(nested->job, "cwd");
    if (!argv || !argv[0] || !env || !cwd || !cwd[0])
        return report(channel, "incomplete job in %s", nested->job);
    if (nested->device && access(nested->device, R_OK | W_OK) < 0)
        return report(channel, "hypervisor device %s: %s", nested->device, strerror(errno));
    if (pipe2(streams[0], O_CLOEXEC) < 0 || pipe2(streams[1], O_CLOEXEC) < 0 ||
        pipe2(streams[2], O_CLOEXEC) < 0 || pipe2(status, O_CLOEXEC) < 0)
        return report(channel, "pipes: %s", strerror(errno));
    pid_t pid = start(nested, argv, env, cwd[0], streams, status[1]);
    if (pid < 0)
        return report(channel, "fork: %s", strerror(errno));
    close(streams[1][1]);
    close(streams[2][1]);
    close(status[1]);
    if (read(status[0], &error, sizeof(error)) == (ssize_t)sizeof(error)) {
        waitpid(pid, NULL, 0);
        return report(channel, "cannot run %s: %s", argv[0], strerror(error));
    }
    close(status[0]);
    send_record(channel, RIG_NESTED_READY, "", 0);
    fcntl(streams[1][0], F_SETFL, O_NONBLOCK);
    fcntl(streams[2][0], F_SETFL, O_NONBLOCK);
    int log = nested->log ? open(nested->log, O_WRONLY | O_CLOEXEC) : -1;
    int result = supervise(channel, pid, streams[1][0], streams[2][0], log, nested->mark);
    if (log >= 0)
        close(log);
    unsigned char bytes[4];
    for (unsigned i = 0; i < 4; ++i)
        bytes[i] = (uint32_t)result >> 8 * i & 0xff;
    send_record(channel, RIG_NESTED_EXIT, bytes, sizeof(bytes));
    return 0;
}

int rig_nested_disk_has_label(const char *disk, const char *label)
{
    /* Offsets in the ext4 superblock, which starts at byte 1024 */
    enum { SUPERBLOCK = 1024, MAGIC = 56, LABEL = 120, LABEL_SIZE = 16 };
    unsigned char block[LABEL + LABEL_SIZE];
    int fd = open(disk, O_RDONLY | O_CLOEXEC);
    if (fd < 0)
        return 0;
    int matches = pread(fd, block, sizeof(block), SUPERBLOCK) == (ssize_t)sizeof(block) &&
                  block[MAGIC] == 0x53 && block[MAGIC + 1] == 0xef &&
                  !strncmp((const char *)block + LABEL, label, LABEL_SIZE);
    close(fd);
    return matches;
}
