/* SPDX-License-Identifier: Apache-2.0 */
/*
 * PCIE0072: A function recovers from MSI and MSI-X enabled together.
 *
 * PCIe Base 6.4 section 6.1.4.3 forbids software to enable MSI and MSI-X
 * together and leaves the behavior undefined. The VMM still has to survive
 * it, and the function must follow Message Control again once only one of
 * them is enabled. The e1000e device of QEMU has both capabilities and
 * raises an interrupt when software writes its Interrupt Cause Set register.
 * Each capability sends its message to its own page of RAM, so the test sees
 * which one was used. What arrives with both enabled is only a note.
 */
#include <inttypes.h>
#include <unistd.h>
#include "machine/guest.h"
#include "machine/port.h"
#include "rig/pci.h"
#include "rig/util.h"

#define E1000E_VENDOR 0x8086
#define E1000E_DEVICE 0x10d3
#define ICR 0xc0
#define ICS 0xc8
#define IMS 0xd0
#define IMC 0xd8
#define IVAR 0xe4
#define CAUSE_LINK 0x00000004u
#define CAUSE_OTHER 0x01000000u
/* Other causes use MSI-X vector 0 */
#define IVAR_OTHER_VECTOR_0 0x00080000u
#define COMMAND_MASTER 0x0004
#define MSI_MESSAGE 0x5a31u
#define MSIX_MESSAGE 0x5a32a5a5u
#define EMPTY 0xffffffffu
#define WAIT_MS 1000
#define QUIET_MS 100

struct nic {
    int fd;
    struct rig_phys_mapping registers;
    struct rig_msix msix;
    uint8_t msi;
    volatile uint32_t *msi_target, *msix_target;
    unsigned failures;
    int status;
    char error[MACHINE_ERROR_SIZE];
};

static void reg_write(const struct nic *nic, unsigned offset, uint32_t value)
{
    rig_mmio_write32((volatile uint8_t *)nic->registers.base + offset, value);
}

static uint32_t config(struct nic *nic, unsigned offset, size_t size)
{
    uint32_t value = 0;
    if (machine_cfg_read(nic->fd, offset, size, &value, nic->error, sizeof(nic->error)) < 0)
        nic->status = -1;
    return value;
}

static void configure(struct nic *nic, unsigned offset, size_t size, uint32_t value)
{
    if (machine_cfg_write(nic->fd, offset, size, value, nic->error, sizeof(nic->error)) < 0)
        nic->status = -1;
}

static void enable(struct nic *nic, int msi, int msix)
{
    uint32_t flags = config(nic, nic->msi + 2, 2) & ~(uint32_t)MSI_CTRL_ENABLE;
    configure(nic, nic->msi + 2, 2, flags | (msi ? MSI_CTRL_ENABLE : 0));
    if (rig_msix_control(&nic->msix, msix ? 0 : RIG_MSIX_ENABLE, msix ? RIG_MSIX_ENABLE : 0,
                         nic->error, sizeof(nic->error)) < 0)
        nic->status = -1;
}

/* Raise one interrupt and return the bit set of messages that arrive, 1 MSI and 2 MSI-X. */
static unsigned raise(struct nic *nic)
{
    reg_write(nic, IMC, UINT32_MAX);
    reg_write(nic, ICR, UINT32_MAX);
    *nic->msi_target = *nic->msix_target = EMPTY;
    __sync_synchronize();
    reg_write(nic, IMS, CAUSE_LINK | CAUSE_OTHER);
    reg_write(nic, ICS, CAUSE_LINK);
    for (unsigned waited = 0; waited < WAIT_MS && *nic->msi_target == EMPTY &&
                              *nic->msix_target == EMPTY; ++waited)
        usleep(1000);
    usleep(QUIET_MS * 1000);
    unsigned arrived = 0;
    if (*nic->msi_target != EMPTY)
        arrived |= *nic->msi_target == MSI_MESSAGE ? 1 : 4;
    if (*nic->msix_target != EMPTY)
        arrived |= *nic->msix_target == MSIX_MESSAGE ? 2 : 4;
    return arrived;
}

static void check(struct nic *nic, int msi, int msix, const char *when)
{
    static const char *const names[] = {"none", "MSI", "MSI-X", "both"};
    unsigned expected = (msi ? 1u : 0u) | (msix ? 2u : 0u);
    enable(nic, msi, msix);
    if (nic->status < 0)
        return;
    unsigned arrived = raise(nic);
    const char *name = arrived < 4 ? names[arrived] : "a wrong value";
    if (msi && msix)
        printf(RIG_TAG "-note with both enabled the message of %s arrives\n", name);
    else if (arrived != expected)
        MACHINE_REPORT(nic->failures, "the message of %s arrives %s, expected %s", name, when,
                       names[expected]);
}

static int prepare(struct nic *nic)
{
    char *error = nic->error;
    size_t size = sizeof(nic->error);
    struct machine_bar registers, table, pba;
    if (machine_command_update(nic->fd, 0, PCI_COMMAND_MEMORY | COMMAND_MASTER, NULL, error,
                               size) < 0 ||
        machine_bar_read(nic->fd, 0, &registers, error, size) < 0)
        return -1;
    if (machine_pci_capability(nic->fd, PCI_CAP_ID_MSI, &nic->msi, error, size) != 1 ||
        rig_msix_layout(nic->fd, &nic->msix.layout, error, size) != 1) {
        snprintf(error, size, "the e1000e device lacks MSI or MSI-X");
        return -1;
    }
    nic->msix.fd = nic->fd;
    if (machine_bar_read(nic->fd, nic->msix.layout.table_bar, &table, error, size) < 0 ||
        machine_bar_read(nic->fd, nic->msix.layout.pba_bar, &pba, error, size) < 0 ||
        rig_msix_map(&nic->msix, table.address + nic->msix.layout.table_offset,
                     pba.address + nic->msix.layout.pba_offset, error, size) < 0)
        return -1;
    if (rig_phys_map(&nic->registers, registers.address, 0x1000) < 0) {
        snprintf(error, size, "cannot map the e1000e registers");
        return -1;
    }
    nic->msi_target = rig_alloc_pages(1);
    nic->msix_target = rig_alloc_pages(1);
    uint64_t msi = rig_virt_to_phys((void *)(uintptr_t)nic->msi_target);
    uint64_t msix = rig_virt_to_phys((void *)(uintptr_t)nic->msix_target);
    int wide = (config(nic, nic->msi + 2, 2) & MSI_CTRL_64BIT) != 0;
    if (!wide && msi >> 32) {
        snprintf(error, size, "the page at 0x%" PRIx64 " exceeds the Message Address", msi);
        return -1;
    }
    configure(nic, nic->msi + 4, 4, (uint32_t)msi);
    if (wide)
        configure(nic, nic->msi + 8, 4, (uint32_t)(msi >> 32));
    configure(nic, nic->msi + (wide ? 12 : 8), 2, MSI_MESSAGE);
    const struct msix_table_entry entry = {
        .msg_addr_lo = (uint32_t)msix, .msg_addr_hi = (uint32_t)(msix >> 32),
        .msg_data = MSIX_MESSAGE,
    };
    rig_msix_write_entry(&nic->msix, 0, &entry);
    reg_write(nic, IVAR, IVAR_OTHER_VECTOR_0);
    return nic->status;
}

static test_result_t msi_and_msix(void *context)
{
    (void)context;
    static struct nic nic;
    char slot[256];
    if (pci_find_device(E1000E_VENDOR, E1000E_DEVICE, slot, sizeof(slot)) != 0)
        TSKIP("the VM has no device with MSI and MSI-X that the test can drive");
    nic.fd = pci_cfg_open(slot);
    if (nic.fd < 0)
        TINFRA("cannot open the configuration space of %s", slot);
    int status = prepare(&nic);
    if (status == 0) {
        check(&nic, 1, 0, "with only MSI enabled");
        check(&nic, 0, 1, "with only MSI-X enabled");
        check(&nic, 1, 1, "");
        check(&nic, 0, 1, "after MSI was disabled again");
        check(&nic, 1, 1, "");
        check(&nic, 1, 0, "after MSI-X was disabled again");
        enable(&nic, 0, 0);
        reg_write(&nic, IMC, UINT32_MAX);
        status = nic.status;
    }
    if (nic.registers.base)
        rig_phys_unmap(&nic.registers);
    rig_msix_unmap(&nic.msix);
    close(nic.fd);
    if (status < 0)
        TINFRA("%s", nic.error);
    return nic.failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(PCIE0072, msi_and_msix,
                      "A function recovers from MSI and MSI-X enabled together",
                      MACHINE_PCIE_6_4, "6.1.4.3");
