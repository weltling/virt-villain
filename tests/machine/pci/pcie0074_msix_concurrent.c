/* SPDX-License-Identifier: Apache-2.0 */
/*
 * PCIE0074: Concurrent writes to the MSI-X Table lose no update.
 *
 * PCIe Base 6.4 sections 7.7.2.5 to 7.7.2.8 make every field of an MSI-X
 * Table entry a read write register of its own. Four threads write
 * addresses, data, Mask bits and the Function Mask at the same time while
 * the admin queue of an NVMe controller interrupts. Each field has one
 * writer, so it must hold the last value of that writer at the end. The
 * controller must complete every command and deliver one interrupt per
 * command once the table is restored.
 */
#include "machine/guest.h"
#include "machine/nvme.h"

static test_result_t msix_concurrent(void *context)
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
        TSKIP("no NVMe controller without a driver can raise interrupts");
    }
    int status = machine_nvme_start(&nvme, probe, 2);
    if (status == 0) {
        const struct rig_msix_source source = machine_nvme_source(&nvme);
        status = rig_msix_check_concurrent(&nvme.msix, &source, &failures, nvme.error,
                                           sizeof(nvme.error));
    }
    machine_nvme_stop(&nvme);
    machine_probes_release(probes, count);
    if (status > 0)
        TSKIP("%s", nvme.error);
    if (status < 0)
        TINFRA("%s", nvme.error);
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(PCIE0074, msix_concurrent,
                      "Concurrent writes to the MSI-X Table lose no update",
                      MACHINE_PCIE_6_4, "7.7.2.5");
