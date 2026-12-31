/* SPDX-License-Identifier: Apache-2.0 */
/*
 * PCIE0068: Hostile accesses leave the other MSI-X state alone.
 *
 * PCIe Base 6.4 section 7.7.2 leaves the result undefined for accesses to
 * the MSI-X Table and PBA that are not aligned full DWORDs or QWORDs, and
 * section 7.7.2.9 for writes to Pending bits. A VMM still has to contain
 * them. The test writes parts of an entry in every other width, writes
 * behind the last entry and behind the PBA and sets every Pending bit. Other
 * entries and the Vector Control of the target must keep their values. The
 * writes behind the structures stay in the 4 KiB block that section 7.7.2
 * reserves for MSI-X, so they reach no other register. An idle function must
 * not send a message when a vector is unmasked after the writes to the PBA.
 */
#include <inttypes.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "machine/guest.h"
#include "machine/pci.h"
#include "rig/irq.h"

#define BLOCK 4096u
#define QUIET_MS 100
#define CONTROL_OFFSET 12

struct target {
    const char *name;
    struct rig_msix msix;
    struct msix_table_entry *expected;
    unsigned failures;
};

struct narrow {
    volatile uint8_t *address;
    unsigned size;
    uint64_t value;
};

static void access_narrow(void *context)
{
    struct narrow *narrow = context;
    switch (narrow->size) {
    case 1:
        rig_mmio_write8(narrow->address, (uint8_t)narrow->value);
        (void)rig_mmio_read8(narrow->address);
        break;
    case 2:
        rig_mmio_write16(narrow->address, (uint16_t)narrow->value);
        (void)rig_mmio_read16(narrow->address);
        break;
#if defined(__x86_64__)
    /* These widths are misaligned here, which faults on ARM64 device memory. */
    case 4:
        __asm__ volatile("movl %1, %0; movl %0, %%eax"
                         : "+m"(*(volatile uint32_t *)narrow->address)
                         : "r"((uint32_t)narrow->value) : "eax", "memory");
        break;
    case 8:
        __asm__ volatile("movq %1, %0; movq %0, %%rax"
                         : "+m"(*(volatile uint64_t *)narrow->address)
                         : "r"(narrow->value) : "rax", "memory");
        break;
#endif
    default:
        break;
    }
}

static struct msix_table_entry pattern(unsigned index)
{
    return (struct msix_table_entry){
        .msg_addr_lo = 0x10203040u + (index << 4), .msg_addr_hi = 0x50607080u ^ index,
        .msg_data = 0x90a0b0c0u ^ index, .vector_ctrl = RIG_MSIX_MASK,
    };
}

/* Compare the table. Entry except may differ in its message but not in Vector Control. */
static void check_table(struct target *target, int except, const char *what)
{
    for (unsigned i = 0; i < target->msix.layout.entries; ++i) {
        struct msix_table_entry actual;
        rig_msix_read_entry(&target->msix, i, &actual);
        const struct msix_table_entry *expected = &target->expected[i];
        if ((int)i == except ? actual.vector_ctrl == expected->vector_ctrl
                             : !memcmp(&actual, expected, sizeof(actual)))
            continue;
        MACHINE_REPORT(target->failures, "%s entry %u reads %08" PRIx32 " %08" PRIx32 " %08"
                       PRIx32 " %08" PRIx32 " after %s", target->name, i, actual.msg_addr_lo,
                       actual.msg_addr_hi, actual.msg_data, actual.vector_ctrl, what);
        return;
    }
}

static int check_narrow(struct target *target, unsigned index)
{
    volatile uint8_t *entry = target->msix.table + (size_t)index * RIG_MSIX_ENTRY_SIZE;
    char what[80];
#if defined(__x86_64__)
    static const unsigned sizes[] = {1, 2, 4, 8};
#else
    static const unsigned sizes[] = {1, 2};
#endif
    for (unsigned i = 0; i < sizeof(sizes) / sizeof(sizes[0]); ++i) {
        unsigned size = sizes[i];
        for (unsigned offset = 0; offset + size <= CONTROL_OFFSET; ++offset) {
#if defined(__x86_64__)
            if (size >= 4 && offset % size == 0)
                continue;
#else
            if (offset % size)
                continue;
#endif
            struct narrow narrow = {.address = entry + offset, .size = size, .value = UINT64_MAX};
            if (machine_try_access(access_narrow, &narrow) < 0)
                return -1;
        }
        snprintf(what, sizeof(what), "writes of %u bytes into entry %u", size, index);
        check_table(target, (int)index, what);
        rig_msix_write_entry(&target->msix, index, &target->expected[index]);
    }
    snprintf(what, sizeof(what), "entry %u was programmed again", index);
    check_table(target, -1, what);
    return 0;
}

/* Write behind a structure of size bytes, up to the end of its last 4 KiB block. */
static int write_behind(struct target *target, uint64_t start, uint64_t size, uint64_t other,
                        uint64_t other_size, const char *what, char *error, size_t error_size)
{
    uint64_t end = start + size, limit = (end + BLOCK - 1) & ~(uint64_t)(BLOCK - 1);
    for (uint64_t address = end; address + 4 <= limit; address += 4) {
        /* The first and last DWORDs are enough. Each access leaves the guest. */
        if (address >= end + 64 && address + 64 < limit)
            continue;
        if (address < other + other_size && other < address + 4)
            continue;
        uint32_t value;
        if (machine_phys_try_write32(address, UINT32_MAX, error, error_size) < 0 ||
            machine_phys_try_read32(address, &value, error, error_size) < 0 ||
            machine_phys_try_write32(address, 0, error, error_size) < 0)
            return -1;
    }
    check_table(target, -1, what);
    return 0;
}

static void write_pba(const struct rig_msix *msix)
{
    for (uint64_t offset = 0; offset < rig_msix_pba_size(&msix->layout); offset += 4)
        rig_mmio_write32(msix->pba + offset, UINT32_MAX);
}

/* Set the Pending bits of masked vectors and unmask them. */
static int check_spurious(struct target *target, struct machine_probe *probe, char *error,
                          size_t size)
{
    struct rig_irq irq;
    unsigned vectors = target->msix.layout.entries < RIG_IRQ_MAX_VECTORS
                     ? target->msix.layout.entries : RIG_IRQ_MAX_VECTORS;
    if (rig_irq_open(&irq, probe->function.path, vectors)) {
        snprintf(error, size, "cannot observe interrupts: %.200s", irq.error);
        return -1;
    }
    int status = machine_command_update(probe->fd, 0, PCI_COMMAND_MEMORY, NULL, error, size);
    for (unsigned i = 0; status == 0 && i < vectors; ++i)
        pci_msix_vector_mask(target->msix.table, i, 1);
    if (status == 0)
        write_pba(&target->msix);
    for (unsigned i = 0; status == 0 && i < vectors; ++i)
        pci_msix_vector_mask(target->msix.table, i, 0);
    usleep(QUIET_MS * 1000);
    for (unsigned i = 0; status == 0 && i < vectors; ++i) {
        uint64_t count;
        if (rig_irq_read(&irq, i, &count) < 0) {
            snprintf(error, size, "%.200s", irq.error);
            status = -1;
        } else if (count) {
            MACHINE_REPORT(target->failures, "%s vector %u delivers %" PRIu64 " messages after a"
                           " write to its Pending bit", target->name, i, count);
        }
    }
    rig_irq_close(&irq);
    return status;
}

static int check_probe(struct machine_probe *probe, unsigned *failures, char *error, size_t size)
{
    struct target target = {.name = machine_pci_name(&probe->function)};
    struct machine_bar bar;
    if (machine_probe_msix(probe, &target.msix, error, size) < 0 ||
        machine_bar_read(probe->fd, target.msix.layout.pba_bar, &bar, error, size) < 0)
        return -1;
    const struct rig_msix_layout *layout = &target.msix.layout;
    unsigned entries = layout->entries;
    struct msix_table_entry *original = calloc(entries, sizeof(*original));
    target.expected = calloc(entries, sizeof(*target.expected));
    int status = original && target.expected ? 0 : -1;
    if (status < 0) {
        snprintf(error, size, "cannot allocate %u entries", entries);
    } else {
        uint64_t table = probe->bar.address + layout->table_offset;
        uint64_t pba = bar.address + layout->pba_offset;
        uint64_t table_size = rig_msix_table_size(layout), pba_size = rig_msix_pba_size(layout);
        rig_msix_read_table(&target.msix, original);
        for (unsigned i = 0; i < entries; ++i)
            target.expected[i] = pattern(i);
        rig_msix_write_table(&target.msix, target.expected);
        const unsigned chosen[] = {0, entries / 2, entries - 1};
        for (unsigned i = 0; status == 0 && i < 3; ++i)
            if (!i || chosen[i] != chosen[i - 1])
                status = check_narrow(&target, chosen[i]);
        if (status < 0)
            snprintf(error, size, "cannot handle SIGBUS");
        if (status == 0)
            status = write_behind(&target, table, table_size, pba, pba_size,
                                  "writes behind the table", error, size);
        if (status == 0)
            status = write_behind(&target, pba, pba_size, table, table_size,
                                  "writes behind the PBA", error, size);
        if (status == 0) {
            write_pba(&target.msix);
            check_table(&target, -1, "writes to the PBA");
        }
        rig_msix_write_table(&target.msix, original);
        if (status == 0)
            status = check_spurious(&target, probe, error, size);
    }
    rig_msix_unmap(&target.msix);
    free(target.expected);
    free(original);
    *failures += target.failures;
    return status;
}

static test_result_t msix_hostile(void *context)
{
    (void)context;
    char error[MACHINE_ERROR_SIZE];
    struct machine_probe *probes;
    size_t count;
    unsigned failures = 0;
    int status = 0;
    if (machine_probes(&probes, &count, error, sizeof(error)) < 0)
        TINFRA("%s", error);
    for (size_t i = 0; status == 0 && i < count; ++i)
        status = check_probe(&probes[i], &failures, error, sizeof(error));
    machine_probes_release(probes, count);
    if (status < 0)
        TINFRA("%s", error);
    if (!count)
        TSKIP("no function without a driver has an MSI-X Table");
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(PCIE0068, msix_hostile,
                      "Hostile accesses leave the other MSI-X state alone",
                      MACHINE_PCIE_6_4, "7.7.2");
