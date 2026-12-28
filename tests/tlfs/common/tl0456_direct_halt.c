/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.2 asserts an ordinary APIC interrupt when a direct timer expires. */
#include "tlfs/program.h"

TLFS_GUEST(TL0456)
{
    apic_enable();
    uint64_t deadline = rdmsr(MSR_CLOCK) + 50 * MS;
    wrmsr(MSR_TIMER_COUNT(0), deadline);
    wrmsr(MSR_TIMER_CONFIG(0), TIMER_DIRECT | TIMER_VECTOR(VECTOR_B) | ENABLE);
    while (!state->interrupts)
        halt();
    CHECK_GE(rdmsr(MSR_CLOCK), deadline);
}

TLFS_PROGRAM_TEST(TL0456, .privileges = SYNIC_TIMERS, .features = TLFS_FEATURE_DIRECT_TIMERS)

REGISTER_TLFS_TEST(TL0456, test,
                   "Direct timer wakes a halted VP",
                   TLFS_SPEC_V6_0B, "12.2");
