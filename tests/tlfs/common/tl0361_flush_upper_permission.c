/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 removes the translation of a listed address after an upper level change. */
#include "tlfs/program.h"

TLFS_GUEST(TL0361)
{
    uint64_t large = 0x800000, table = PAGE(8);
    uint64_t directory = TLFS_STATE_BASE + 2 * TLFS_STATE_PAGE + 8 * (large >> 21);
    ENABLE_HYPERCALLS();
    store(table, PAGE(0) | PTE_RW);
    store(directory, table | PTE_RW);
    store(large, MARK(0));
    store(directory, table | PTE_PRESENT);
    flush_entry(vp, 0, large);
    CHECK_EQ(STATUS(flush_list(vp, read_cr3(), 0, 1, 1)), 0);
    CHECK_FAULT(try_store(state, large, MARK(1)), VECTOR_PF);
    CHECK_EQ(load(PAGE(0)), MARK(0));
}

TLFS_PROGRAM_TEST(TL0361, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0361, test,
                   "Upper level permission change is visible after an address list flush",
                   TLFS_SPEC_V6_0B, "9.4");
