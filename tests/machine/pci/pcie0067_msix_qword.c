/* SPDX-License-Identifier: Apache-2.0 */
/*
 * PCIE0067: QWORD and DWORD accesses to MSI-X structures agree.
 *
 * PCIe Base 6.4 section 7.7.2 allows aligned full DWORD and aligned full
 * QWORD accesses to the MSI-X Table and PBA. The implementation note in
 * section 6.1.4.2 lets software fill Message Address and Message Upper
 * Address with one QWORD, and Message Data and Vector Control as well while
 * the entry is masked. The test writes each half of every entry in one width
 * and reads it in the other. It also compares both widths on the PBA.
 */
#include <inttypes.h>
#include <stdlib.h>
#include "machine/guest.h"
#include "machine/pci.h"

static uint64_t read_pair(volatile uint8_t *address)
{
    uint64_t low = rig_mmio_read32(address);
    return low | (uint64_t)rig_mmio_read32(address + 4) << 32;
}

static void write_pair(volatile uint8_t *address, uint64_t value)
{
    rig_mmio_write32(address, (uint32_t)value);
    rig_mmio_write32(address + 4, (uint32_t)(value >> 32));
}

static void check_half(const char *name, volatile uint8_t *address, unsigned entry,
                       const char *half, uint64_t value, unsigned *failures)
{
    rig_mmio_write64(address, value);
    uint64_t actual = read_pair(address);
    if (actual != value)
        MACHINE_REPORT(*failures, "%s entry %u %s reads 0x%016" PRIx64 " as DWORDs after a QWORD"
                       " write of 0x%016" PRIx64, name, entry, half, actual, value);
    /* Bits 1:0 of Message Address and all of Vector Control but the Mask bit stay. */
    value ^= UINT64_C(0x3c3c3c3c);
    write_pair(address, value);
    actual = rig_mmio_read64(address);
    if (actual != value)
        MACHINE_REPORT(*failures, "%s entry %u %s reads 0x%016" PRIx64 " as a QWORD after DWORD"
                       " writes of 0x%016" PRIx64, name, entry, half, actual, value);
}

static int check_probe(struct machine_probe *probe, unsigned *failures, char *error, size_t size)
{
    const char *name = machine_pci_name(&probe->function);
    struct rig_msix msix;
    if (machine_probe_msix(probe, &msix, error, size) < 0)
        return -1;
    for (unsigned i = 0; i < msix.layout.entries; ++i) {
        volatile uint8_t *entry = msix.table + (size_t)i * RIG_MSIX_ENTRY_SIZE;
        struct msix_table_entry original;
        rig_msix_read_entry(&msix, i, &original);
        uint64_t control = (uint64_t)(original.vector_ctrl & ~RIG_MSIX_MASK) << 32;
        check_half(name, entry, i, "Message Address", UINT64_C(0x1122334455667780) ^
                   ((uint64_t)i << 36 | i << 8), failures);
        check_half(name, entry + 8, i, "Message Data and a clear Mask bit",
                   control | (0x99aabbccu ^ i), failures);
        check_half(name, entry + 8, i, "Message Data and a set Mask bit",
                   control | (uint64_t)RIG_MSIX_MASK << 32 | (0x99aabbccu ^ i), failures);
        rig_msix_write_entry(&msix, i, &original);
    }
    for (uint64_t offset = 0; offset < rig_msix_pba_size(&msix.layout); offset += 8) {
        uint64_t wide = rig_mmio_read64(msix.pba + offset), narrow = read_pair(msix.pba + offset);
        if (wide != narrow)
            MACHINE_REPORT(*failures, "%s PBA offset 0x%" PRIx64 " reads 0x%016" PRIx64 " as a"
                           " QWORD and 0x%016" PRIx64 " as DWORDs", name, offset, wide, narrow);
    }
    rig_msix_unmap(&msix);
    return 0;
}

static test_result_t msix_qword(void *context)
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

REGISTER_MACHINE_TEST(PCIE0067, msix_qword,
                      "QWORD and DWORD accesses to MSI-X structures agree",
                      MACHINE_PCIE_6_4, "7.7.2");
