/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.5 starts a timer on a count write only when AutoEnable is set. */
#include "tlfs/program.h"

TLFS_GUEST(TL0228)
{
    SETUP_SINT1();
    wrmsr(MSR_TIMER_CONFIG(0), TIMER_SINT(1));
    wrmsr(MSR_TIMER_COUNT(0), rdmsr(MSR_CLOCK) + MS);
    CHECK_EQ(rdmsr(MSR_TIMER_CONFIG(0)) & ENABLE, 0);
    EXPECT_QUIET();
    CHECK_EQ(message_type(SLOT(PAGE(0), 1)), 0);
}

TLFS_PROGRAM_TEST(TL0228, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0228, test, "Count write without AutoEnable does not start the timer",
                   TLFS_SPEC_V6_0B, "12.5");
