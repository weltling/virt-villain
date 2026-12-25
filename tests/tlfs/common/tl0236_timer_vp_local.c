/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.5 associates the timer MSRs with each VP. */
#include "tlfs/program.h"

TLFS_GUEST(TL0236)
{
    if (vp == 0) {
        for (unsigned i = 0; i < 4; ++i) {
            wrmsr(MSR_TIMER_COUNT(i), MARK(i));
            wrmsr(MSR_TIMER_CONFIG(i), TIMER_SINT(i + 1) | TIMER_PERIODIC);
        }
    }
    SYNC();
    for (unsigned i = 0; i < 4; ++i)
        CHECK_EQ(rdmsr(MSR_TIMER_CONFIG(i)),
                 vp ? 0 : TIMER_SINT(i + 1) | TIMER_PERIODIC);
}

TLFS_PROGRAM_TEST(TL0236, .vps = 2, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0236, test, "Timer registers are separate for each VP",
                   TLFS_SPEC_V6_0B, "12.5");
