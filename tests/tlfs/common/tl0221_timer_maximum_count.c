/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 12.5 expires a one shot timer only when the reference counter reaches the
 * count.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0221)
{
    SETUP_SINT1();
    wrmsr(MSR_TIMER_COUNT(0), UINT64_MAX);
    wrmsr(MSR_TIMER_CONFIG(0), TIMER_SINT(1) | ENABLE);
    EXPECT_QUIET();
    CHECK_EQ(message_type(SLOT(PAGE(0), 1)), 0);
    CHECK_EQ(rdmsr(MSR_TIMER_CONFIG(0)) & ENABLE, ENABLE);
}

TLFS_PROGRAM_TEST(TL0221, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0221, test, "One shot timer with the maximum count does not expire",
                   TLFS_SPEC_V6_0B, "12.5");
