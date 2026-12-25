/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.8 gives each VP its own SynIC registers and pages. */
#include "tlfs/program.h"

TLFS_GUEST(TL0211)
{
    synic_enable(PAGE(vp));
    wrmsr(MSR_SINT(1), VECTOR_A);
    SYNC();
    if (vp == 1) {
        timer_start(0, 1, 0);
        WAIT(message_type(SLOT(PAGE(vp), 1)) == TIMER_MESSAGE);
        EXPECT_INTERRUPTS(1);
    }
    SYNC();
    if (vp == 0) {
        EXPECT_QUIET();
        CHECK_EQ(message_type(SLOT(PAGE(vp), 1)), 0);
    }
}

TLFS_PROGRAM_TEST(TL0211, .vps = 2, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0211, test, "Timer message on VP1 reaches only the SIM page of VP1",
                   TLFS_SPEC_V6_0B, "11.8");
