/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.5 disables an enabled timer immediately when SINTx is set to zero. */
#include "tlfs/program.h"

TLFS_GUEST(TL0226)
{
    timer_start(0, 1, 10000 * MS);
    CHECK_EQ(rdmsr(MSR_TIMER_CONFIG(0)) & ENABLE, ENABLE);
    wrmsr(MSR_TIMER_CONFIG(0), ENABLE);
    CHECK_EQ(rdmsr(MSR_TIMER_CONFIG(0)) & ENABLE, 0);
}

TLFS_PROGRAM_TEST(TL0226, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0226, test, "Enabling a timer with SINTx zero clears Enable immediately",
                   TLFS_SPEC_V6_0B, "12.5");
