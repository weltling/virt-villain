/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.5 starts a timer when Enable is set after the count was written. */
#include "tlfs/program.h"

TLFS_GUEST(TL0229)
{
    SETUP_SINT1();
    uint64_t deadline = rdmsr(MSR_CLOCK) + 5 * MS;
    wrmsr(MSR_TIMER_COUNT(0), deadline);
    wrmsr(MSR_TIMER_CONFIG(0), TIMER_SINT(1) | ENABLE);
    EXPECT_INTERRUPTS(1);
    CHECK_GE(rdmsr(MSR_CLOCK), deadline);
    CHECK_EQ(MESSAGE_EXPIRATION(SLOT(PAGE(0), 1)), deadline);
}

TLFS_PROGRAM_TEST(TL0229, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0229, test, "Timer enabled after its count write expires at the deadline",
                   TLFS_SPEC_V6_0B, "12.5");
