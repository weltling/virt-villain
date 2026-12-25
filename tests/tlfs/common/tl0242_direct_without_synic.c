/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.2 does not use a SINT for a direct timer. */
#include "tlfs/program.h"

TLFS_GUEST(TL0242)
{
    apic_enable();
    wrmsr(MSR_SCONTROL, 0);
    wrmsr(MSR_SIMP, 0);
    uint64_t deadline = rdmsr(MSR_CLOCK) + 5 * MS;
    wrmsr(MSR_TIMER_COUNT(0), deadline);
    wrmsr(MSR_TIMER_CONFIG(0), TIMER_DIRECT | TIMER_VECTOR(VECTOR_B) | ENABLE);
    EXPECT_INTERRUPTS(1);
    CHECK_EQ(state->vectors[0], VECTOR_B);
    CHECK_GE(rdmsr(MSR_CLOCK), deadline);
}

TLFS_PROGRAM_TEST(TL0242, .privileges = SYNIC_TIMERS, .features = TLFS_FEATURE_DIRECT_TIMERS)

REGISTER_TLFS_TEST(TL0242, test, "Direct timer works with the SynIC disabled",
                   TLFS_SPEC_V6_0B, "12.2");
