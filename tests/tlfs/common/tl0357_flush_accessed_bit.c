/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 9.4 removes the cached translation, so the next access walks the tables
 * again.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0357)
{
    enum { ACCESSED = 1 << 5, DIRTY = 1 << 6 };
    ENABLE_HYPERCALLS();
    map(0, PAGE(0) | PTE_RW);
    load(WINDOW(0));
    CHECK_EQ(load(TLFS_STATE_PT) & ACCESSED, ACCESSED);
    map(0, PAGE(0) | PTE_RW);
    CHECK_EQ(STATUS(flush_space(vp, read_cr3(), 0, 1)), 0);
    CHECK_EQ(load(TLFS_STATE_PT) & (ACCESSED | DIRTY), 0);
    load(WINDOW(0));
    CHECK_EQ(load(TLFS_STATE_PT) & (ACCESSED | DIRTY), ACCESSED);
}

TLFS_PROGRAM_TEST(TL0357, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0357, test,
                   "Flush after clearing the accessed bit makes the processor set it again",
                   TLFS_SPEC_V6_0B, "9.4");
