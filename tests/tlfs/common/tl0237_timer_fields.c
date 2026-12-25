/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 12.5 defines read and write access for the timer configuration and count
 * fields.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0237)
{
    const uint64_t config = TIMER_SINT(5) | TIMER_AUTO | TIMER_LAZY | TIMER_PERIODIC;
    for (unsigned i = 0; i < 4; ++i) {
        /* Write the count first because AutoEnable starts the timer on a count write. */
        wrmsr(MSR_TIMER_COUNT(i), MARK(i));
        wrmsr(MSR_TIMER_CONFIG(i), config);
        CHECK_EQ(rdmsr(MSR_TIMER_COUNT(i)), MARK(i));
        CHECK_EQ(rdmsr(MSR_TIMER_CONFIG(i)), config);
    }
}

TLFS_PROGRAM_TEST(TL0237, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0237, test,
                   "Timer configuration and count keep every defined field while disabled",
                   TLFS_SPEC_V6_0B, "12.5");
