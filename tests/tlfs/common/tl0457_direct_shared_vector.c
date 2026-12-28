/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.2 asserts an ordinary APIC interrupt when a direct timer expires. */
#include "tlfs/program.h"

TLFS_GUEST(TL0457)
{
    SETUP_SINT1();
    wrmsr(MSR_TIMER_COUNT(0), 1);
    wrmsr(MSR_TIMER_CONFIG(0), TIMER_DIRECT | TIMER_VECTOR(VECTOR_A) | ENABLE);
    EXPECT_INTERRUPTS(1);
    timer_start(1, 1, 0);
    EXPECT_INTERRUPTS(2);
    CHECK_EQ(MESSAGE_TIMER(SLOT(PAGE(0), 1)), 1);
}

TLFS_PROGRAM_TEST(TL0457, .privileges = SYNIC_TIMERS, .features = TLFS_FEATURE_DIRECT_TIMERS)

REGISTER_TLFS_TEST(TL0457, test,
                   "Direct and message timers with one vector both arrive",
                   TLFS_SPEC_V6_0B, "12.2");
