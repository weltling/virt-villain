/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.5 disables a timer for a zero count independently of AutoEnable. */
#include "tlfs/program.h"

TLFS_GUEST(TL0225)
{
    wrmsr(MSR_TIMER_CONFIG(0), TIMER_SINT(1) | TIMER_AUTO);
    wrmsr(MSR_TIMER_COUNT(0), rdmsr(MSR_CLOCK) + 10000 * MS);
    CHECK_EQ(rdmsr(MSR_TIMER_CONFIG(0)) & ENABLE, ENABLE);
    wrmsr(MSR_TIMER_COUNT(0), 0);
    CHECK_EQ(rdmsr(MSR_TIMER_CONFIG(0)) & ENABLE, 0);
}

TLFS_PROGRAM_TEST(TL0225, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0225, test, "Writing count zero disables a timer with AutoEnable set",
                   TLFS_SPEC_V6_0B, "12.5");
