/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 9.4 removes the cached translation, so the next write sets the dirty bit
 * again.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0358)
{
    enum { ACCESSED = 1 << 5, DIRTY = 1 << 6 };
    ENABLE_HYPERCALLS();
    map(0, PAGE(0) | PTE_RW);
    store(WINDOW(0), MARK(0));
    CHECK_EQ(load(TLFS_STATE_PT) & DIRTY, DIRTY);
    map(0, PAGE(0) | PTE_RW | ACCESSED);
    CHECK_EQ(STATUS(flush_space(vp, read_cr3(), 0, 1)), 0);
    CHECK_EQ(load(TLFS_STATE_PT) & DIRTY, 0);
    store(WINDOW(0), MARK(1));
    CHECK_EQ(load(TLFS_STATE_PT) & DIRTY, DIRTY);
}

TLFS_PROGRAM_TEST(TL0358, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0358, test,
                   "Flush after clearing the dirty bit makes the next write set it again",
                   TLFS_SPEC_V6_0B, "9.4");
