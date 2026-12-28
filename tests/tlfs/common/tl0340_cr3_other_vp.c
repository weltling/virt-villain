/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 9.1 keeps the operation of one VP from affecting valid translations of
 * another.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0340)
{
    enum { ROUNDS = 20000 };
    if (vp == 0) {
        store(PAGE(0), MARK(0));
        map(0, PAGE(0) | PTE_RW);
    }
    SYNC();
    for (unsigned i = 0; i < ROUNDS; ++i) {
        if (vp == 0)
            write_cr3(read_cr3());
        CHECK_EQ(load(WINDOW(0)), MARK(0));
    }
    SYNC();
}

TLFS_PROGRAM_TEST(TL0340, .vps = 2)

REGISTER_TLFS_TEST(TL0340, test,
                   "MOV to CR3 on VP0 does not disturb VP1 running the same address space",
                   TLFS_SPEC_V6_0B, "9.1");
