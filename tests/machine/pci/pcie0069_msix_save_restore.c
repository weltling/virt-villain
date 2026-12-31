/* SPDX-License-Identifier: Apache-2.0 */
/*
 * PCIE0069: MSI-X Enable, masks and every table entry survive save and
 * restore.
 *
 * PCIe Base 6.4 sections 7.7.2.2 and 7.7.2.5 to 7.7.2.8 have the function
 * keep Message Control, Message Address, Message Data and Vector Control as
 * software wrote them. Saving and restoring the VM must not change them. The
 * test fills the whole table of every function without a driver with
 * distinct messages and alternating Mask bits and enables MSI-X. Every
 * second function also gets the Function Mask. The functions are idle and
 * send no message.
 */
#include <inttypes.h>
#include <stdlib.h>
#include "machine/guest.h"
#include "machine/host.h"
#include "machine/pci.h"
#include "machine/port.h"

#define MAX_BUTTONS 8
#define RESTORE_TIMEOUT_MS 120000

struct saved {
    struct machine_probe *probe;
    struct rig_msix msix;
    struct msix_table_entry *original, *expected;
    uint32_t control, previous;
};

/* A valid x86 message. The idle function never sends it, so ARM64 can use it as well. */
static struct msix_table_entry message(unsigned index)
{
    return (struct msix_table_entry){
        .msg_addr_lo = 0xfee00000u | (index & 0xff) << 12,
        .msg_addr_hi = 0, .msg_data = 0x4000u | (0x20 + index % 0xc0),
        .vector_ctrl = index & 1 ? RIG_MSIX_MASK : 0,
    };
}

static int prepare(struct saved *saved, int function_mask, char *error, size_t size)
{
    int fd = saved->probe->fd;
    if (machine_probe_msix(saved->probe, &saved->msix, error, size) < 0)
        return -1;
    unsigned entries = saved->msix.layout.entries;
    unsigned flags = saved->msix.layout.capability + PCI_MSIX_FLAGS;
    saved->original = calloc(entries, sizeof(*saved->original));
    saved->expected = calloc(entries, sizeof(*saved->expected));
    if (!saved->original || !saved->expected) {
        snprintf(error, size, "cannot allocate %u entries", entries);
        return -1;
    }
    rig_msix_read_table(&saved->msix, saved->original);
    for (unsigned i = 0; i < entries; ++i)
        saved->expected[i] = message(i);
    rig_msix_write_table(&saved->msix, saved->expected);
    if (machine_cfg_read(fd, flags, 2, &saved->previous, error, size) < 0 ||
        rig_msix_control(&saved->msix, 0,
                         RIG_MSIX_ENABLE | (function_mask ? RIG_MSIX_FUNCTION_MASK : 0), error,
                         size) < 0)
        return -1;
    return machine_cfg_read(fd, flags, 2, &saved->control, error, size);
}

static int check(const struct saved *saved, unsigned *failures, char *error, size_t size)
{
    const char *name = machine_pci_name(&saved->probe->function);
    struct msix_table_entry actual;
    uint32_t control;
    if (machine_cfg_read(saved->probe->fd, saved->msix.layout.capability + PCI_MSIX_FLAGS, 2,
                         &control, error, size) < 0)
        return -1;
    if (control != saved->control)
        MACHINE_REPORT(*failures, "%s Message Control reads 0x%04" PRIx32 " after the restore"
                       " instead of 0x%04" PRIx32, name, control, saved->control);
    int index = rig_msix_compare(&saved->msix, saved->expected, &actual);
    if (index >= 0)
        MACHINE_REPORT(*failures, "%s entry %d reads %08" PRIx32 " %08" PRIx32 " %08" PRIx32
                       " %08" PRIx32 " after the restore instead of %08" PRIx32 " %08" PRIx32
                       " %08" PRIx32 " %08" PRIx32, name, index, actual.msg_addr_lo,
                       actual.msg_addr_hi, actual.msg_data, actual.vector_ctrl,
                       saved->expected[index].msg_addr_lo, saved->expected[index].msg_addr_hi,
                       saved->expected[index].msg_data, saved->expected[index].vector_ctrl);
    for (uint64_t word = 0; word < rig_msix_pba_size(&saved->msix.layout) / 4; ++word) {
        uint32_t pending = pci_msix_pending32(saved->msix.pba, (unsigned)word);
        if (pending)
            MACHINE_REPORT(*failures, "%s PBA DWORD %" PRIu64 " reads 0x%08" PRIx32 " after the"
                           " restore of an idle function", name, word, pending);
    }
    return 0;
}

static void undo(struct saved *saved)
{
    char error[MACHINE_ERROR_SIZE];
    if (saved->control)
        machine_cfg_write(saved->probe->fd, saved->msix.layout.capability + PCI_MSIX_FLAGS, 2,
                          saved->previous, error, sizeof(error));
    if (saved->expected && saved->original)
        rig_msix_write_table(&saved->msix, saved->original);
    rig_msix_unmap(&saved->msix);
    free(saved->original);
    free(saved->expected);
}

static test_result_t msix_save_restore(void *context)
{
    (void)context;
    char error[MACHINE_ERROR_SIZE];
    struct machine_probe *probes;
    size_t count;
    if (!machine_host_available())
        TSKIP("the sidecar cannot save and restore the VM on this VMM");
    if (machine_probes(&probes, &count, error, sizeof(error)) < 0)
        TINFRA("%s", error);
    if (!count) {
        machine_probes_release(probes, count);
        TSKIP("no function without a driver has an MSI-X Table");
    }
    struct saved *saved = calloc(count, sizeof(*saved));
    if (!saved)
        TINFRA("cannot allocate %zu functions", count);
    int status = 0;
    for (size_t i = 0; i < count; ++i) {
        saved[i].probe = &probes[i];
        if (status == 0)
            status = prepare(&saved[i], i & 1, error, sizeof(error));
    }
    int buttons[MAX_BUTTONS];
    size_t button_count = status == 0 ? machine_power_buttons(buttons, MAX_BUTTONS) : 0;
    if (status == 0 && !button_count) {
        snprintf(error, sizeof(error), "no Power Button input device receives the restore signal");
        status = -1;
    }
    unsigned failures = 0;
    if (status == 0) {
        machine_host_request("save-restore");
        if (!machine_power_button_wait(buttons, button_count, RESTORE_TIMEOUT_MS)) {
            snprintf(error, sizeof(error), "the host did not signal a finished restore within"
                     " 120 s");
            status = -1;
        }
    }
    for (size_t i = 0; status == 0 && i < count; ++i)
        status = check(&saved[i], &failures, error, sizeof(error));
    for (size_t i = 0; i < count; ++i)
        undo(&saved[i]);
    free(saved);
    machine_probes_release(probes, count);
    if (status < 0)
        TINFRA("%s", error);
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(PCIE0069, msix_save_restore,
                      "MSI-X Enable, masks and every table entry survive save and restore",
                      MACHINE_PCIE_6_4, "7.7.2.2");
