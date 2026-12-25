/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 9.4 guarantees the effect of a flush on return even while the target VP uses
 * the mapping.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0086)
{
    enum { ROUNDS = 5000, PAGES = 8 };
    if (vp == 0) {
        ENABLE_HYPERCALLS();
        map(0, PAGE(0) | PTE_RW);
    }
    SYNC();
    if (vp == 0) {
        for (uint64_t i = 1; i <= ROUNDS; ++i) {
            store(PAGE(i % PAGES), i);
            map(0, PAGE(i % PAGES) | PTE_RW);
            CHECK_EQ(STATUS(flush_space(vp, read_cr3(), 0, 2)), 0);
            SHARED[0] = i;
        }
    } else {
        /* Every page holds the round that mapped it, so a stale mapping yields a lower value. */
        for (uint64_t flushed = 0; flushed < ROUNDS;) {
            flushed = SHARED[0];
            CHECK_GE(load(WINDOW(0)), flushed);
        }
    }
}

TLFS_PROGRAM_TEST(TL0086, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0086, test,
                   "VP1 never uses a stale mapping while VP0 remaps and flushes in a loop",
                   TLFS_SPEC_V6_0B, "9.4");
