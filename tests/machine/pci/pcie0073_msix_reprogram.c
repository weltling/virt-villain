/* SPDX-License-Identifier: Apache-2.0 */
/*
 * PCIE0073: A live MSI-X entry can change its message without harm.
 *
 * PCIe Base 6.4 section 6.1.4.2 forbids software to change the message of an
 * unmasked entry, and section 6.1.4.5 leaves the result undefined. The VMM
 * must contain it. One thread keeps writing valid and invalid messages into
 * entry 0 while the admin queue of an NVMe controller interrupts on it. The
 * controller must complete every command. After software masks the entry and
 * programs it properly, one command must deliver one interrupt.
 */
#include "machine/guest.h"
#include "machine/nvme.h"

static test_result_t msix_reprogram(void *context)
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
        status = rig_msix_check_reprogram(&nvme.msix, &source, &failures, nvme.error,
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

REGISTER_MACHINE_TEST(PCIE0073, msix_reprogram,
                      "A live MSI-X entry can change its message without harm",
                      MACHINE_PCIE_6_4, "6.1.4.5");
