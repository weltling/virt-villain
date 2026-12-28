/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.9 gives each VP its own SIM page. */
#include "tlfs/program.h"

TLFS_GUEST(TL0510)
{
    /* VP1 uses a second address space, in which the window maps its own page. */
    if (vp == 1) {
        write_cr3(build_space(4));
        store(PAGE(7), PAGE(1) | PTE_RW);
    } else {
        map(0, PAGE(0) | PTE_RW);
    }
    synic_enable(PAGE(vp));
    wrmsr(MSR_SINT(1), VECTOR_A);
    SYNC();
    for (uint32_t i = 1; i <= 20; ++i) {
        uint64_t deadline = timer_start(vp, 1, 0);
        EXPECT_INTERRUPTS(i);
        CHECK_EQ(message_type(SLOT(WINDOW(0), 1)), TIMER_MESSAGE);
        CHECK_EQ(MESSAGE_TIMER(SLOT(WINDOW(0), 1)), vp);
        CHECK_EQ(MESSAGE_EXPIRATION(SLOT(WINDOW(0), 1)), deadline);
        store32(SLOT(WINDOW(0), 1), 0);
        wrmsr(MSR_EOM, 0);
    }
    SYNC();
}

TLFS_PROGRAM_TEST(TL0510, .vps = 2, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0510, test,
                   "SIM pages of both VPs work at the same guest virtual address",
                   TLFS_SPEC_V6_0B, "11.9");
