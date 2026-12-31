/* SPDX-License-Identifier: Apache-2.0 */
/*
 * PCIE0066: MSI-X structures share no 4 KiB block with NVMe registers.
 *
 * PCIe Base 6.4 section 7.7.2 lets a BAR hold the MSI-X Table or PBA beside
 * other registers only if they have no naturally aligned 4 KiB block in
 * common. A test must know the other registers to check that. NVMe places
 * the controller registers at offset 0 of BAR 0 and the doorbells from
 * offset 1000h, two per queue pair. The Number of Queues feature gives the
 * count of I/O queues.
 */
#include <inttypes.h>
#include "machine/guest.h"
#include "machine/nvme.h"

#define GET_FEATURES 0x0a
#define NUMBER_OF_QUEUES 0x07

static test_result_t msix_isolation(void *context)
{
    (void)context;
    static struct machine_nvme nvme;
    struct machine_probe *probes;
    size_t count;
    unsigned failures = 0;
    if (machine_probes(&probes, &count, nvme.error, sizeof(nvme.error)) < 0)
        TINFRA("%s", nvme.error);
    struct machine_probe *probe = machine_nvme_find(probes, count);
    if (!probe) {
        machine_probes_release(probes, count);
        TSKIP("no NVMe controller without a driver, whose registers the test knows");
    }
    int status = machine_nvme_start(&nvme, probe, 0);
    uint32_t queues;
    if (status == 0 &&
        !machine_nvme_admin(&nvme, GET_FEATURES, NUMBER_OF_QUEUES, 0, &queues)) {
        snprintf(nvme.error, sizeof(nvme.error), "Get Features does not return Number of Queues");
        status = -1;
    }
    if (status == 0) {
        const struct rig_msix_layout *layout = &nvme.msix.layout;
        /* Both counts are zero based. Queue 0 is the admin queue. */
        uint32_t submission = queues & 0xffff, completion = queues >> 16;
        uint32_t last = (submission > completion ? submission : completion) + 1;
        uint64_t length = MACHINE_NVME_DOORBELLS + 2ull * nvme.stride * (last + 1);
        printf(RIG_TAG "-note registers end at 0x%" PRIx64 " of BAR 0, table in BAR %u at 0x%"
               PRIx64 ", PBA in BAR %u at 0x%" PRIx64 "\n", length, layout->table_bar,
               layout->table_offset, layout->pba_bar, layout->pba_offset);
        if (rig_msix_shares_page(layout, 0, 0, length))
            MACHINE_REPORT(failures, "NVMe registers up to 0x%" PRIx64 " share a 4 KiB block with"
                           " the MSI-X Table or PBA", length);
    }
    machine_nvme_stop(&nvme);
    machine_probes_release(probes, count);
    if (status > 0)
        TSKIP("%s", nvme.error);
    if (status < 0)
        TINFRA("%s", nvme.error);
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(PCIE0066, msix_isolation,
                      "MSI-X structures share no 4 KiB block with NVMe registers",
                      MACHINE_PCIE_6_4, "7.7.2");
