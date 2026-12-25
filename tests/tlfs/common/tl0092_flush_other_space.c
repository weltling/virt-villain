/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 9.4 selects the flushed address space by its CR3 value, not by the space of
 * the caller.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0092)
{
    uint64_t space = PAGE(8), table = PAGE(11);
    if (vp == 0) {
        ENABLE_HYPERCALLS();
        build_space(8);
        store(PAGE(0), MARK(0));
        store(PAGE(1), MARK(1));
        store(table, PAGE(0) | PTE_RW);
    }
    SYNC();
    if (vp == 1) {
        write_cr3(space);
        CHECK_EQ(load(WINDOW(0)), MARK(0));
    }
    SYNC();
    if (vp == 0) {
        store(table, PAGE(1) | PTE_RW);
        CHECK_EQ(STATUS(flush_space(vp, space, 0, 2)), 0);
    }
    SYNC();
    if (vp == 1)
        CHECK_EQ(load(WINDOW(0)), MARK(1));
}

TLFS_PROGRAM_TEST(TL0092, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0092, test,
                   "Flush of address space B from VP0 running A takes effect on VP1 running B",
                   TLFS_SPEC_V6_0B, "9.4");
