/* SPDX-License-Identifier: Apache-2.0 */
/* Run a nested job on the host: JOB DEVICE CHANNEL. Or check a disk: label DISK LABEL. */
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "rig/nested.h"

int main(int argc, char **argv)
{
    if (argc != 4)
        return 2;
    if (!strcmp(argv[1], "label"))
        return !rig_nested_disk_has_label(argv[2], argv[3]);
    struct rig_nested nested = {
        .job = argv[1], .device = strcmp(argv[2], "-") ? argv[2] : NULL,
        .log = getenv("NESTED_LOG"), .mark = "MARK",
        .channel = open(argv[3], O_WRONLY | O_CLOEXEC),
    };
    /* Firmware noise before the stream must not matter. */
    if (nested.channel < 0 || write(nested.channel, "RIG-noise\r\n", 11) != 11)
        return 2;
    rig_nested_run(&nested);
    for (;;)
        pause();
}
