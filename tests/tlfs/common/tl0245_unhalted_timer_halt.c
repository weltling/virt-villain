/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.6 accumulates time for this timer only while the VP is not halted. */
#include "tlfs/program.h"

TLFS_GUEST(TL0245)
{
    enum { UNHALTED_ENABLE = 1 << 8 };
    SETUP_SINT1();
    wrmsr(MSR_UNHALTED_COUNT, 50 * MS);
    uint64_t deadline = timer_start(0, 1, 200 * MS);
    wrmsr(MSR_UNHALTED_CONFIG, UNHALTED_ENABLE | VECTOR_B);
    while (rdmsr(MSR_CLOCK) < deadline)
        halt();
    wrmsr(MSR_UNHALTED_CONFIG, 0);
    irq_on();
    WAIT(message_type(SLOT(PAGE(0), 1)) == TIMER_MESSAGE);
    irq_off();
    CHECK_EQ(state->interrupts, 1);
    CHECK_EQ(state->vectors[0], VECTOR_A);
}

TLFS_PROGRAM_TEST(TL0245, .privileges = SYNIC_TIMERS | TLFS_ACCESS_APIC,
                  .features = TLFS_FEATURE_UNHALTED_TIMER)

REGISTER_TLFS_TEST(TL0245, test, "Time unhalted timer accumulates no time while the VP is halted",
                   TLFS_SPEC_V6_0B, "12.6");
