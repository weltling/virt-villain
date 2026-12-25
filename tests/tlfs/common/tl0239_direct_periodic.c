/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.2 keeps a periodic direct timer enabled across expirations. */
#include "tlfs/program.h"

TLFS_GUEST(TL0239)
{
    apic_enable();
    uint64_t start = rdmsr(MSR_CLOCK);
    wrmsr(MSR_TIMER_COUNT(0), 2 * MS);
    wrmsr(MSR_TIMER_CONFIG(0), TIMER_DIRECT | TIMER_VECTOR(VECTOR_A) | TIMER_PERIODIC | ENABLE);
    irq_on();
    WAIT(state->interrupts >= 5);
    CHECK_GE(rdmsr(MSR_CLOCK), start + 5 * 2 * MS);
    CHECK_EQ(rdmsr(MSR_TIMER_CONFIG(0)) & ENABLE, ENABLE);
    wrmsr(MSR_TIMER_CONFIG(0), 0);
    irq_off();
    for (unsigned i = 0; i < 5; ++i)
        CHECK_EQ(state->vectors[i], VECTOR_A);
}

TLFS_PROGRAM_TEST(TL0239, .privileges = SYNIC_TIMERS, .features = TLFS_FEATURE_DIRECT_TIMERS)

REGISTER_TLFS_TEST(TL0239, test,
                   "Direct periodic timer raises its vector repeatedly and stays enabled",
                   TLFS_SPEC_V6_0B, "12.2");
