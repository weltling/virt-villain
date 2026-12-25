/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.5 disables a one shot timer when it expires, also in direct mode. */
#include "tlfs/program.h"

TLFS_GUEST(TL0240)
{
    apic_enable();
    uint64_t deadline = rdmsr(MSR_CLOCK) + 5 * MS;
    wrmsr(MSR_TIMER_COUNT(0), deadline);
    wrmsr(MSR_TIMER_CONFIG(0), TIMER_DIRECT | TIMER_VECTOR(VECTOR_B) | ENABLE);
    EXPECT_INTERRUPTS(1);
    CHECK_EQ(state->vectors[0], VECTOR_B);
    CHECK_GE(rdmsr(MSR_CLOCK), deadline);
    CHECK_EQ(rdmsr(MSR_TIMER_CONFIG(0)) & ENABLE, 0);
    EXPECT_QUIET();
}

TLFS_PROGRAM_TEST(TL0240, .privileges = SYNIC_TIMERS, .features = TLFS_FEATURE_DIRECT_TIMERS)

REGISTER_TLFS_TEST(TL0240, test, "Direct one shot timer disables itself after expiration",
                   TLFS_SPEC_V6_0B, "12.5");
