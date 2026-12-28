/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 9.4 guarantees that the flush has taken effect on the target VP when the call
 * returns.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0354)
{
    enum { ROUNDS = 3000 };
    if (vp == 0) {
        ENABLE_HYPERCALLS();
        map(0, PAGE(0) | PTE_RW);
    }
    SYNC();
    if (vp == 0) {
        for (uint64_t i = 1; i <= ROUNDS; ++i) {
            store(PAGE(i % 8), i);
            map(0, PAGE(i % 8) | PTE_RW);
            CHECK_EQ(STATUS(flush_space(vp, read_cr3(), 0, 2)), 0);
            SHARED[0] = i;
        }
    } else {
        for (uint64_t flushed = 0; flushed < ROUNDS;) {
            CHECK_EQ(STATUS(flush_space(vp, read_cr3(), 0, 1)), 0);
            flushed = SHARED[0];
            CHECK_GE(load(WINDOW(0)), flushed);
        }
    }
    SYNC();
}

TLFS_PROGRAM_TEST(TL0354, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0354, test,
                   "Flush reaches a VP that is itself in a flush call",
                   TLFS_SPEC_V6_0B, "9.4");
