/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 9.4 lets VPs flush each other at the same time without losing a flush or a
 * VP.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0087)
{
    enum { ROUNDS = 2000, PAGES = 4 };
    if (vp == 0)
        ENABLE_HYPERCALLS();
    map(vp, PAGE(vp * PAGES) | PTE_RW);
    SYNC();
    for (uint64_t i = 1; i <= ROUNDS; ++i) {
        uint64_t page = PAGE(vp * PAGES + i % PAGES);
        store(page, i);
        map(vp, page | PTE_RW);
        CHECK_EQ(STATUS(flush_space(vp, read_cr3(), 0, 3)), 0);
        SHARED[vp] = i;
        CHECK_EQ(load(WINDOW(vp)), i);
        uint64_t flushed = SHARED[!vp];
        CHECK_GE(load(WINDOW(!vp)), flushed);
    }
    SYNC();
}

TLFS_PROGRAM_TEST(TL0087, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0087, test, "Both VPs flush each other in a loop without stale mappings",
                   TLFS_SPEC_V6_0B, "9.4");
