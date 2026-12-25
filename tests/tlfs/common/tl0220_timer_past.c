/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.5 expires a one shot timer immediately when its count is in the past. */
#include "tlfs/program.h"

TLFS_GUEST(TL0220)
{
    SETUP_SINT1();
    wrmsr(MSR_TIMER_COUNT(0), 1);
    wrmsr(MSR_TIMER_CONFIG(0), TIMER_SINT(1) | ENABLE);
    EXPECT_INTERRUPTS(1);
    CHECK_EQ(MESSAGE_EXPIRATION(SLOT(PAGE(0), 1)), 1);
    CHECK_EQ(rdmsr(MSR_TIMER_CONFIG(0)) & ENABLE, 0);
}

TLFS_PROGRAM_TEST(TL0220, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0220, test, "One shot timer with a count in the past expires immediately",
                   TLFS_SPEC_V6_0B, "12.5");
