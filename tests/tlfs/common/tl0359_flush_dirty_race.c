/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 9.4 guarantees that the flush has taken effect on the target VP when the call
 * returns.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0359)
{
    enum { ROUNDS = 3000, DIRTY_BIT = 6 };
    if (vp == 0) {
        ENABLE_HYPERCALLS();
        map(0, PAGE(0) | PTE_RW);
    }
    SYNC();
    if (vp == 1) {
        for (uint64_t i = 1; !SHARED[0]; ++i)
            store(WINDOW(0), i);
        return;
    }
    for (unsigned i = 0; i < ROUNDS; ++i) {
        __asm__ volatile ("lock btrq %1, %0"
                          : "+m"(*(volatile uint64_t *)(uintptr_t)TLFS_STATE_PT)
                          : "r"((uint64_t)DIRTY_BIT) : "cc", "memory");
        CHECK_EQ(STATUS(flush_space(vp, read_cr3(), 0, 2)), 0);
        uint64_t before = load(PAGE(0));
        delay(1000);
        /* A write after the flush must be visible in the dirty bit. */
        if (load(PAGE(0)) != before)
            CHECK_EQ(load(TLFS_STATE_PT) >> DIRTY_BIT & 1, 1);
    }
    SHARED[0] = 1;
}

TLFS_PROGRAM_TEST(TL0359, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0359, test,
                   "Remote flush after clearing the dirty bit loses no write of VP1",
                   TLFS_SPEC_V6_0B, "9.4");
