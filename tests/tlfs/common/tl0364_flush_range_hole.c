/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 9.4 ignores addresses beyond the GVA space, but not the valid part of a
 * range.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0364)
{
    /* The last page below the hole of a 48 bit address space. */
    uint64_t last = UINT64_C(0x00007ffffffff000);
    uint64_t pdpt = PAGE(8), directory = PAGE(9), table = PAGE(10);
    ENABLE_HYPERCALLS();
    store(PAGE(0), MARK(0));
    store(PAGE(1), MARK(1));
    store(TLFS_STATE_BASE + 8 * 255, pdpt | PTE_RW);
    store(pdpt + 8 * 511, directory | PTE_RW);
    store(directory + 8 * 511, table | PTE_RW);
    store(table + 8 * 511, PAGE(0) | PTE_RW);
    CHECK_EQ(load(last), MARK(0));
    store(table + 8 * 511, PAGE(1) | PTE_RW);
    flush_entry(vp, 0, last | 5);
    uint64_t result = flush_list(vp, read_cr3(), 0, 1, 1);
    CHECK_EQ(STATUS(result), 0);
    CHECK_EQ(REPS(result), 1);
    CHECK_EQ(load(last), MARK(1));
}

TLFS_PROGRAM_TEST(TL0364, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0364, test,
                   "Range that crosses into the noncanonical hole flushes its valid part",
                   TLFS_SPEC_V6_0B, "9.4");
