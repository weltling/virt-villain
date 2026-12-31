/* SPDX-License-Identifier: Apache-2.0 */
/*
 * PCIE0070: A pending MSI-X message survives save and restore.
 *
 * PCIe Base 6.4 section 6.1.4.5 has the function set the Pending bit of a
 * masked vector instead of sending its message, and send the message once
 * software unmasks the vector. Saving and restoring the VM in between must
 * not lose or repeat it. The admin queue of an NVMe controller raises the
 * interrupt while vector 0 is masked. After the restore the Pending bit must
 * still be set, and the unmasked vector must deliver exactly one message.
 * A further command then checks that delivery still works.
 */
#include <inttypes.h>
#include "machine/guest.h"
#include "machine/host.h"
#include "machine/nvme.h"
#include "rig/pci.h"

#define MAX_BUTTONS 8
#define RESTORE_TIMEOUT_MS 120000
#define QUIET_MS 200

static int fail(struct machine_nvme *nvme, const char *message)
{
    snprintf(nvme->error, sizeof(nvme->error), "%s", message);
    return -1;
}

static int save_restore(struct machine_nvme *nvme)
{
    int buttons[MAX_BUTTONS];
    size_t count = machine_power_buttons(buttons, MAX_BUTTONS);
    if (!count)
        return fail(nvme, "no Power Button input device receives the restore signal");
    machine_host_request("save-restore");
    if (!machine_power_button_wait(buttons, count, RESTORE_TIMEOUT_MS))
        return fail(nvme, "the host did not signal a finished restore within 120 s");
    return 0;
}

/* Check that vector 0 delivers one message more than before. */
static int check_count(struct machine_nvme *nvme, uint64_t *before, const char *what,
                       unsigned *failures)
{
    uint64_t count;
    if (machine_nvme_interrupts(nvme, *before + 1, MACHINE_NVME_TIMEOUT_MS, &count) < 0 ||
        machine_nvme_interrupts(nvme, *before + 2, QUIET_MS, &count) < 0)
        return -1;
    if (count != *before + 1)
        MACHINE_REPORT(*failures, "vector 0 delivers %" PRIu64 " messages %s, expected 1",
                       count - *before, what);
    *before = count;
    return 0;
}

static int check(struct machine_nvme *nvme, unsigned *failures)
{
    uint64_t before, count;
    if (machine_nvme_interrupts(nvme, 0, 0, &before) < 0)
        return -1;
    if (pci_msix_vector_mask(nvme->msix.table, 0, 1) < 0)
        return fail(nvme, "the Mask bit of vector 0 does not change");
    if (!machine_nvme_identify(nvme))
        return fail(nvme, "an Identify command does not complete");
    machine_nvme_consume(nvme);
    if (!(pci_msix_pending32(nvme->msix.pba, 0) & 1))
        return fail(nvme, "the Pending bit of masked vector 0 stays clear, see PCIE0055");
    if (save_restore(nvme) < 0 || machine_nvme_interrupts(nvme, before + 1, QUIET_MS, &count) < 0)
        return -1;
    if (count != before)
        MACHINE_REPORT(*failures, "masked vector 0 delivers %" PRIu64 " messages over the"
                       " restore", count - before);
    if (!(pci_msix_pending32(nvme->msix.pba, 0) & 1))
        MACHINE_REPORT(*failures, "the Pending bit of vector 0 is clear after the restore");
    before = count;
    if (pci_msix_vector_mask(nvme->msix.table, 0, 0) < 0)
        return fail(nvme, "the Mask bit of vector 0 does not change after the restore");
    if (check_count(nvme, &before, "after the restore and an unmask", failures) < 0)
        return -1;
    if (pci_msix_pending32(nvme->msix.pba, 0) & 1)
        MACHINE_REPORT(*failures, "the Pending bit of vector 0 stays set after its message");
    if (!machine_nvme_identify(nvme)) {
        MACHINE_REPORT(*failures, "an Identify command does not complete after the restore");
        return 0;
    }
    machine_nvme_consume(nvme);
    return check_count(nvme, &before, "for a command after the restore", failures);
}

static test_result_t msix_pending_restore(void *context)
{
    (void)context;
    static struct machine_nvme nvme;
    struct machine_probe *probes;
    size_t count;
    unsigned failures = 0;
    if (!machine_host_available())
        TSKIP("the sidecar cannot save and restore the VM on this VMM");
    if (machine_probes(&probes, &count, nvme.error, sizeof(nvme.error)) < 0)
        TINFRA("%s", nvme.error);
    struct machine_probe *probe = machine_nvme_find(probes, count);
    if (!probe) {
        machine_probes_release(probes, count);
        TSKIP("no NVMe controller without a driver can raise interrupts");
    }
    int status = machine_nvme_start(&nvme, probe, 1);
    if (status == 0)
        status = check(&nvme, &failures);
    machine_nvme_stop(&nvme);
    machine_probes_release(probes, count);
    if (status > 0)
        TSKIP("%s", nvme.error);
    if (status < 0)
        TINFRA("%s", nvme.error);
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(PCIE0070, msix_pending_restore,
                      "A pending MSI-X message survives save and restore",
                      MACHINE_PCIE_6_4, "6.1.4.5");
