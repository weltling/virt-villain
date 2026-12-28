/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 removes translations that depend on a changed upper level entry. */
#include "tlfs/program.h"

TLFS_GUEST(TL0360)
{
    uint64_t large = 0x800000, table = PAGE(8);
    uint64_t directory = TLFS_STATE_BASE + 2 * TLFS_STATE_PAGE + 8 * (large >> 21);
    ENABLE_HYPERCALLS();
    store(PAGE(0), MARK(0));
    store(PAGE(1), MARK(1));
    store(table, PAGE(0) | PTE_RW);
    store(PAGE(9), PAGE(1) | PTE_RW);
    store(directory, table | PTE_RW);
    CHECK_EQ(load(large), MARK(0));
    store(directory, PAGE(9) | PTE_RW);
    CHECK_EQ(STATUS(flush_space(vp, read_cr3(), 0, 1)), 0);
    CHECK_EQ(load(large), MARK(1));
}

TLFS_PROGRAM_TEST(TL0360, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0360, test,
                   "Upper level entry change is visible after an address space flush",
                   TLFS_SPEC_V6_0B, "9.4");
