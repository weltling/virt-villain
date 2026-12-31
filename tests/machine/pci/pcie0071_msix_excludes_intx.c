/* SPDX-License-Identifier: Apache-2.0 */
/*
 * PCIE0071: A function with MSI-X enabled signals no legacy interrupt.
 *
 * PCIe Base 6.4 sections 6.1.4.3 and 7.7.2.2 make MSI-X and INTx mutually
 * exclusive. Interrupt Status in section 7.5.1.1.4 is set while a legacy
 * interrupt is pending in the function, whether Interrupt Disable is set or
 * not. The test keeps Interrupt Disable set, so nothing reaches Linux, and
 * lets the admin queue of an NVMe controller interrupt. With MSI-X disabled
 * Interrupt Status must be set until the completion is consumed. With MSI-X
 * enabled it must stay clear, and the masked vector must become pending
 * instead. The legacy interrupt must return once MSI-X is disabled again.
 */
#include <inttypes.h>
#include "machine/guest.h"
#include "machine/nvme.h"
#include "machine/port.h"
#include "rig/pci.h"

/* Run a command and return Interrupt Status before and after its completion is consumed. */
static int interrupt_status(struct machine_nvme *nvme, int *raised, int *consumed)
{
    uint32_t before, after;
    int fd = nvme->probe->fd;
    if (!machine_nvme_identify(nvme)) {
        snprintf(nvme->error, sizeof(nvme->error), "an Identify command does not complete");
        return -1;
    }
    if (machine_cfg_read(fd, PCI_STATUS, 2, &before, nvme->error, sizeof(nvme->error)) < 0)
        return -1;
    machine_nvme_consume(nvme);
    if (machine_cfg_read(fd, PCI_STATUS, 2, &after, nvme->error, sizeof(nvme->error)) < 0)
        return -1;
    *raised = (before & PCI_STATUS_INTERRUPT) != 0;
    *consumed = (after & PCI_STATUS_INTERRUPT) != 0;
    return 0;
}

static int check_legacy(struct machine_nvme *nvme, const char *when, unsigned *failures)
{
    int raised, consumed;
    if (interrupt_status(nvme, &raised, &consumed) < 0)
        return -1;
    if (!raised || consumed)
        MACHINE_REPORT(*failures, "Interrupt Status reads %d with a completion and %d after it"
                       " was consumed %s, expected 1 and 0", raised, consumed, when);
    return 0;
}

static int check(struct machine_nvme *nvme, unsigned *failures)
{
    char *error = nvme->error;
    size_t size = sizeof(nvme->error);
    int raised, consumed;
    if (check_legacy(nvme, "with MSI-X disabled", failures) < 0)
        return -1;
    if (pci_msix_vector_mask(nvme->msix.table, 0, 1) < 0) {
        snprintf(error, size, "the Mask bit of vector 0 does not change");
        return -1;
    }
    if (rig_msix_control(&nvme->msix, 0, RIG_MSIX_ENABLE, error, size) < 0 ||
        interrupt_status(nvme, &raised, &consumed) < 0)
        return -1;
    if (raised || consumed)
        MACHINE_REPORT(*failures, "Interrupt Status reads %d with a completion and %d after it"
                       " was consumed with MSI-X enabled, expected 0 and 0", raised, consumed);
    if (!(pci_msix_pending32(nvme->msix.pba, 0) & 1))
        MACHINE_REPORT(*failures, "masked vector 0 is not pending with MSI-X enabled");
    if (rig_msix_control(&nvme->msix, RIG_MSIX_ENABLE, 0, error, size) < 0)
        return -1;
    return check_legacy(nvme, "after MSI-X was disabled again", failures);
}

static test_result_t msix_excludes_intx(void *context)
{
    (void)context;
    static struct machine_nvme nvme;
    struct machine_probe *probes;
    size_t count;
    unsigned failures = 0;
    uint32_t pin = 0;
    uint16_t command = 0;
    if (machine_probes(&probes, &count, nvme.error, sizeof(nvme.error)) < 0)
        TINFRA("%s", nvme.error);
    struct machine_probe *probe = machine_nvme_find(probes, count);
    int status = probe ? machine_cfg_read(probe->fd, PCI_INTERRUPT_PIN, 1, &pin, nvme.error,
                                          sizeof(nvme.error)) : 0;
    if (status == 0 && !pin) {
        machine_probes_release(probes, count);
        TSKIP("no NVMe controller without a driver has a legacy interrupt");
    }
    if (status == 0)
        status = machine_command_update(probe->fd, 0, PCI_COMMAND_INTX_DISABLE, &command,
                                        nvme.error, sizeof(nvme.error));
    if (status == 0) {
        status = machine_nvme_start(&nvme, probe, 0);
        if (status == 0)
            status = check(&nvme, &failures);
        machine_nvme_stop(&nvme);
        char error[MACHINE_ERROR_SIZE];
        machine_command_update(probe->fd, PCI_COMMAND_INTX_DISABLE,
                               command & PCI_COMMAND_INTX_DISABLE, NULL, error, sizeof(error));
    }
    machine_probes_release(probes, count);
    if (status > 0)
        TSKIP("%s", nvme.error);
    if (status < 0)
        TINFRA("%s", nvme.error);
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(PCIE0071, msix_excludes_intx,
                      "A function with MSI-X enabled signals no legacy interrupt",
                      MACHINE_PCIE_6_4, "6.1.4.3");
