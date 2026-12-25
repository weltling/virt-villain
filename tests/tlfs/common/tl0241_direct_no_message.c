/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.2 asserts an interrupt instead of sending a message in direct mode. */
#include "tlfs/program.h"

TLFS_GUEST(TL0241)
{
    SETUP_SINT1();
    uint64_t deadline = rdmsr(MSR_CLOCK) + 5 * MS;
    wrmsr(MSR_TIMER_COUNT(0), deadline);
    wrmsr(MSR_TIMER_CONFIG(0), TIMER_DIRECT | TIMER_VECTOR(VECTOR_B) | ENABLE);
    EXPECT_INTERRUPTS(1);
    CHECK_EQ(state->vectors[0], VECTOR_B);
    CHECK_GE(rdmsr(MSR_CLOCK), deadline);
    for (unsigned i = 0; i < 16; ++i)
        CHECK_EQ(message_type(SLOT(PAGE(0), i)), 0);
}

TLFS_PROGRAM_TEST(TL0241, .privileges = SYNIC_TIMERS, .features = TLFS_FEATURE_DIRECT_TIMERS)

REGISTER_TLFS_TEST(TL0241, test, "Direct timer writes no message with the SIM page enabled",
                   TLFS_SPEC_V6_0B, "12.2");
