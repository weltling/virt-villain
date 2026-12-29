/* SPDX-License-Identifier: Apache-2.0 */
/*
 * Init of a nested system. It runs one command from a job disk and reports to
 * the host over the second serial port. Everything that the kernel and this
 * program print goes to the first one. The host ends the VM.
 */
#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <termios.h>
#include <unistd.h>
#include "rig/cmdline.h"
#include "rig/guest.h"
#include "rig/nested.h"

#define TAG "rig-nested"
#define CHANNEL "/dev/ttyS1"
#define ROOT "/job"
#define DISK_WAIT_MS 10000

static int open_channel(void)
{
    struct termios settings;
    int fd = open(CHANNEL, O_RDWR | O_NOCTTY | O_CLOEXEC);
    if (fd < 0 || tcgetattr(fd, &settings) < 0)
        return -1;
    cfmakeraw(&settings);
    cfsetspeed(&settings, B115200);
    return tcsetattr(fd, TCSANOW, &settings) < 0 ? -1 : fd;
}

/* Names of disks depend on the carrier and on the order of their detection. */
static int find_disk(const char *label, char *disk, size_t size)
{
    DIR *directory = opendir("/sys/class/block");
    struct dirent *entry;
    int found = 0;
    while (directory && !found && (entry = readdir(directory))) {
        if (entry->d_name[0] == '.')
            continue;
        snprintf(disk, size, "/dev/%s", entry->d_name);
        found = rig_nested_disk_has_label(disk, label);
    }
    if (directory)
        closedir(directory);
    return found;
}

static int mount_disk(int channel, const char *label, const char *path, unsigned long flags)
{
    char disk[300];
    int found;
    for (int waited = 0; !(found = find_disk(label, disk, sizeof(disk))) &&
                         waited < DISK_WAIT_MS; waited += 10)
        usleep(10000);
    if (!found)
        return rig_nested_fail(channel, "no disk with the label %s", label);
    if (mount(disk, path, "ext4", flags, NULL) < 0)
        return rig_nested_fail(channel, "mount %s from %s: %s", label, disk, strerror(errno));
    return 0;
}

static int prepare(int channel)
{
    static const char *const shared[] = {"/dev", "/proc", "/sys"};
    /* The kernel may lack these. */
    mount("debugfs", "/sys/kernel/debug", "debugfs", 0, NULL);
    mount("tracefs", "/sys/kernel/tracing", "tracefs", 0, NULL);
    mkdir(ROOT, 0755);
    if (mount_disk(channel, RIG_NESTED_JOB_LABEL, ROOT, 0) < 0 ||
        mount_disk(channel, RIG_NESTED_VMM_LABEL, ROOT "/.nested/vmm", MS_RDONLY) < 0)
        return -1;
    mkdir("/dev/pts", 0755);
    mkdir("/dev/shm", 01777);
    mount("devpts", "/dev/pts", "devpts", 0, "ptmxmode=0666");
    mount("tmpfs", "/dev/shm", "tmpfs", 0, NULL);
    for (unsigned i = 0; i < sizeof(shared) / sizeof(shared[0]); ++i) {
        char path[64];
        snprintf(path, sizeof(path), ROOT "%s", shared[i]);
        mkdir(path, 0755);
        if (mount(shared[i], path, NULL, MS_BIND | MS_REC, NULL) < 0)
            return rig_nested_fail(channel, "bind %s: %s", shared[i], strerror(errno));
    }
    return 0;
}

int main(void)
{
    char cmdline[4096] = {0}, device[128] = {0}, mark[128] = {0};
    setvbuf(stdout, NULL, _IONBF, 0);
    if (!rig_guest_is_init()) {
        fprintf(stderr, "error: execute only as /init of a nested system\n");
        return 2;
    }
    rig_guest_mounts(1, TAG);
    int channel = open_channel();
    if (channel < 0) {
        printf(TAG "-infra %s: %s\n", CHANNEL, strerror(errno));
        rig_guest_wait();
    }
    if (rig_cmdline_read(cmdline, sizeof(cmdline))) {
        rig_cmdline_value(cmdline, TAG ".device", device, sizeof(device));
        rig_cmdline_value(cmdline, TAG ".mark", mark, sizeof(mark));
    }
    if (prepare(channel) == 0) {
        struct rig_nested nested = {
            .job = ROOT "/.nested", .root = ROOT, .device = device[0] ? device : NULL,
            .log = mark[0] ? "/dev/kmsg" : NULL, .mark = mark, .channel = channel,
        };
        rig_nested_run(&nested);
    }
    tcdrain(channel);
    rig_guest_wait();
}
