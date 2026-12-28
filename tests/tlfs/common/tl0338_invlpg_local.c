/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 9.1 limits the legacy operations to one processor, so the other VP needs its
 * own.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0338)
{
    if (vp == 0) {
        store(PAGE(0), MARK(0));
        store(PAGE(1), MARK(1));
        map(0, PAGE(0) | PTE_RW);
    }
    SYNC();
    CHECK_EQ(load(WINDOW(0)), MARK(0));
    SYNC();
    if (vp == 0) {
        map(0, PAGE(1) | PTE_RW);
        invlpg(WINDOW(0));
        CHECK_EQ(load(WINDOW(0)), MARK(1));
    }
    SYNC();
    if (vp == 1) {
        /* The stale value is allowed here. Only the own INVLPG makes the change certain. */
        invlpg(WINDOW(0));
        CHECK_EQ(load(WINDOW(0)), MARK(1));
    }
}

TLFS_PROGRAM_TEST(TL0338, .vps = 2)

REGISTER_TLFS_TEST(TL0338, test,
                   "INVLPG on one VP leaves the mapping of the other VP to its own flush",
                   TLFS_SPEC_V6_0B, "9.1");
