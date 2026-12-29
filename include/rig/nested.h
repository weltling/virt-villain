/* SPDX-License-Identifier: Apache-2.0 */
#ifndef RIG_NESTED_H
#define RIG_NESTED_H

/*
 * A nested system reports to the host over one byte channel. RIG_NESTED_MAGIC
 * starts the stream. Every record is a type byte, a 16 bit little endian
 * length and that many bytes.
 */
#define RIG_NESTED_MAGIC "RIG-NESTED-1\n"
#define RIG_NESTED_READY 'R'  /* The command runs. No data */
#define RIG_NESTED_STDOUT 'O' /* Output of the command */
#define RIG_NESTED_STDERR 'E'
#define RIG_NESTED_EXIT 'X'   /* 32 bit little endian wait status */
#define RIG_NESTED_FAILURE 'F' /* Text. The system could not run the command */

/* Labels of the ext4 disks with the VMM and with the files of one run */
#define RIG_NESTED_VMM_LABEL "rig-vmm"
#define RIG_NESTED_JOB_LABEL "rig-job"

struct rig_nested {
    const char *job;    /* Directory with the files argv, env and cwd */
    const char *root;   /* Root directory of the command, or NULL */
    const char *device; /* Hypervisor device that must be usable, or NULL */
    const char *log;    /* Kernel log device, or NULL */
    const char *mark;   /* Lines of stdout with this text also go to log */
    int channel;
};

/*
 * Run the command of a job and forward its output. argv and env hold strings
 * that each end with a zero byte. The stdin of the command stays open without
 * data. Return 0 after an exit record and -1 after a failure record.
 */
int rig_nested_run(const struct rig_nested *nested);
/* Report that the system could not prepare a job. Always returns -1. */
int rig_nested_fail(int channel, const char *format, ...)
    __attribute__((format(printf, 2, 3)));
/* Return 1 if disk holds an ext4 file system with this label. */
int rig_nested_disk_has_label(const char *disk, const char *label);

#endif
