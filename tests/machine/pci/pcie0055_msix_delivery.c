/* SPDX-License-Identifier: Apache-2.0 */
/*
 * PCIE0055: MSI-X masks hold back messages and set Pending bits.
 *
 * PCIe Base 6.4 section 6.1.4.5 prohibits a message while its vector or the
 * whole function is masked. The function then sets the Pending bit of the
 * vector, sends the message once software unmasks it and clears the bit.
 * The test needs a device that interrupts on request, so it brings up the
 * admin queue of an NVMe controller without a driver. Each Identify command
 * completes with an interrupt on vector 0, which VFIO counts. One command
 * runs without a mask, one while the Mask bit in Vector Control is set and
 * one while Function Mask in Message Control is set.
 */
#include <inttypes.h>
#include "machine/guest.h"
#include "machine/nvme.h"
#include "rig/pci.h"

#define QUIET_MS 200

static int set_mask(struct machine_nvme *nvme, int whole_function, int masked)
{
    if (whole_function)
        return rig_msix_control(&nvme->msix, masked ? 0 : RIG_MSIX_FUNCTION_MASK,
                                masked ? RIG_MSIX_FUNCTION_MASK : 0, nvme->error,
                                sizeof(nvme->error));
    if (pci_msix_vector_mask(nvme->msix.table, 0, masked) == 0)
        return 0;
    snprintf(nvme->error, sizeof(nvme->error), "the Mask bit of vector 0 does not change");
    return -1;
}

static int check_mask(struct machine_nvme *nvme, int whole_function, unsigned *failures)
{
    const char *name = whole_function ? "Function Mask" : "the vector Mask bit";
    uint64_t before, during, after;
    if (machine_nvme_interrupts(nvme, 0, 0, &before) < 0 ||
        set_mask(nvme, whole_function, 1) < 0)
        return -1;
    if (!machine_nvme_identify(nvme)) {
        snprintf(nvme->error, sizeof(nvme->error), "an Identify command does not complete");
        return -1;
    }
    if (machine_nvme_interrupts(nvme, before + 1, QUIET_MS, &during) < 0)
        return -1;
    uint32_t pending = pci_msix_pending32(nvme->msix.pba, 0);
    if (set_mask(nvme, whole_function, 0) < 0 ||
        machine_nvme_interrupts(nvme, before + 1, MACHINE_NVME_TIMEOUT_MS, &after) < 0)
        return -1;
    uint32_t cleared = pci_msix_pending32(nvme->msix.pba, 0);
    machine_nvme_consume(nvme);
    if (during != before)
        MACHINE_REPORT(*failures, "vector 0 delivers %" PRIu64 " messages while %s is set",
                       during - before, name);
    else if (!(pending & 1))
        MACHINE_REPORT(*failures, "the Pending bit of vector 0 stays clear while %s holds back"
                       " its message", name);
    if (after != before + 1)
        MACHINE_REPORT(*failures, "vector 0 delivered %" PRIu64 " messages in total after %s was"
                       " cleared, expected 1", after - before, name);
    if (cleared & 1)
        MACHINE_REPORT(*failures, "the Pending bit of vector 0 stays set after %s was cleared",
                       name);
    return 0;
}

static test_result_t msix_delivery(void *context)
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
    int status = machine_nvme_start(&nvme, probe, 1);
    uint64_t delivered = 0;
    if (status == 0 && !machine_nvme_identify(&nvme)) {
        snprintf(nvme.error, sizeof(nvme.error), "an Identify command does not complete");
        status = -1;
    }
    if (status == 0)
        status = machine_nvme_interrupts(&nvme, 1, MACHINE_NVME_TIMEOUT_MS, &delivered);
    if (status == 0) {
        machine_nvme_consume(&nvme);
        if (delivered != 1)
            MACHINE_REPORT(failures, "an Identify command raised %" PRIu64 " interrupts on an"
                           " unmasked vector, expected 1", delivered);
        else
            status = check_mask(&nvme, 0, &failures);
    }
    if (status == 0 && delivered == 1)
        status = check_mask(&nvme, 1, &failures);
    machine_nvme_stop(&nvme);
    machine_probes_release(probes, count);
    if (status > 0)
        TSKIP("%s", nvme.error);
    if (status < 0)
        TINFRA("%s", nvme.error);
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(PCIE0055, msix_delivery,
                      "MSI-X masks hold back messages and set Pending bits",
                      MACHINE_PCIE_6_4, "6.1.4.5");
