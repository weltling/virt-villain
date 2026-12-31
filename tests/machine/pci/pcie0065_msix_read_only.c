/* SPDX-License-Identifier: Apache-2.0 */
/*
 * PCIE0065: The MSI-X Capability keeps its table size and locations.
 *
 * PCIe Base 6.4 sections 7.7.2.2 to 7.7.2.4 make Table Size, Table Offset,
 * Table BIR, PBA Offset and PBA BIR read only. Section 7.4 Table 7-2 does not
 * let software alter such bits. The test writes the inverse, all ones and
 * zeros to these fields. Each must read as before and entry 0 of the table
 * must still answer at the same address.
 */
#include <inttypes.h>
#include <stdlib.h>
#include "machine/guest.h"
#include "machine/pci.h"
#include "machine/port.h"
#include "rig/pci.h"

#define PATTERN 0x65727475u

static int check_field(struct machine_probe *probe, unsigned offset, size_t size, uint32_t mask,
                       const char *field, unsigned *failures, char *error, size_t error_size)
{
    uint32_t original;
    if (machine_cfg_read(probe->fd, offset, size, &original, error, error_size) < 0)
        return -1;
    const uint32_t values[] = {~original, UINT32_MAX, 0};
    for (unsigned i = 0; i < sizeof(values) / sizeof(values[0]); ++i) {
        uint32_t actual;
        if (machine_cfg_try(probe->fd, offset, size, mask, values[i], &actual, error,
                            error_size) < 0)
            return -1;
        if ((actual ^ original) & mask)
            MACHINE_REPORT(*failures, "%s %s changes from 0x%" PRIx32 " to 0x%" PRIx32
                           " after a write of 0x%" PRIx32, machine_pci_name(&probe->function),
                           field, original & mask, actual & mask, values[i] & mask);
    }
    return 0;
}

static int check_probe(struct machine_probe *probe, unsigned *failures, char *error, size_t size)
{
    struct rig_msix_layout layout;
    uint32_t saved, actual;
    uint64_t address = machine_probe_register(probe, probe->bar.address);
    if (rig_msix_layout(probe->fd, &layout, error, size) != 1 ||
        machine_probe_enable(probe, error, size) < 0 ||
        machine_phys_read32(address, &saved, error, size) < 0 ||
        machine_phys_write32(address, PATTERN, error, size) < 0 ||
        check_field(probe, layout.capability + PCI_MSIX_FLAGS, 2, RIG_MSIX_TABLE_SIZE,
                    "Table Size", failures, error, size) < 0 ||
        check_field(probe, layout.capability + 4, 4, UINT32_MAX, "Table Offset and BIR",
                    failures, error, size) < 0 ||
        check_field(probe, layout.capability + 8, 4, UINT32_MAX, "PBA Offset and BIR",
                    failures, error, size) < 0 ||
        machine_phys_read32(address, &actual, error, size) < 0)
        return -1;
    if (actual != PATTERN)
        MACHINE_REPORT(*failures, "%s entry 0 reads 0x%08" PRIx32 " at its address after the"
                       " writes, expected 0x%08x", machine_pci_name(&probe->function), actual,
                       PATTERN);
    return machine_phys_write32(address, saved, error, size);
}

static test_result_t msix_read_only(void *context)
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

REGISTER_MACHINE_TEST(PCIE0065, msix_read_only,
                      "The MSI-X Capability keeps its table size and locations",
                      MACHINE_PCIE_6_4, "7.7.2.3");
