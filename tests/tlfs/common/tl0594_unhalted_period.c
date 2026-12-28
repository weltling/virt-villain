/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.6 defines the timer that runs only while the VP is not halted. */
#include "tlfs/program.h"

TLFS_GUEST(TL0594)
{
    enum { UNHALTED_ENABLE = 1 << 8 };
    apic_enable();
    enum { PERIOD = 5 };
    uint64_t start = rdmsr(MSR_CLOCK);
    wrmsr(MSR_UNHALTED_COUNT, PERIOD * MS);
    wrmsr(MSR_UNHALTED_CONFIG, UNHALTED_ENABLE | VECTOR_B);
    irq_on();
    for (uint64_t i = 1; i <= 10; ++i) {
        WAIT(state->interrupts >= i);
        CHECK_GE(rdmsr(MSR_CLOCK) - start, i * PERIOD * MS);
    }
    irq_off();
    wrmsr(MSR_UNHALTED_CONFIG, 0);
}

TLFS_PROGRAM_TEST(TL0594, .privileges = SYNIC_TIMERS | TLFS_ACCESS_APIC,
                  .features = TLFS_FEATURE_UNHALTED_TIMER)

REGISTER_TLFS_TEST(TL0594, test,
                   "Unhalted timer never fires before its period",
                   TLFS_SPEC_V6_0B, "12.6");
