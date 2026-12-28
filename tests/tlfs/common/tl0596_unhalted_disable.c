/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.6 defines the timer that runs only while the VP is not halted. */
#include "tlfs/program.h"

TLFS_GUEST(TL0596)
{
    enum { UNHALTED_ENABLE = 1 << 8 };
    apic_enable();
    wrmsr(MSR_UNHALTED_COUNT, 2 * MS);
    wrmsr(MSR_UNHALTED_CONFIG, UNHALTED_ENABLE | VECTOR_B);
    irq_on();
    WAIT(state->interrupts >= 3);
    wrmsr(MSR_UNHALTED_CONFIG, 0);
    delay(QUIET >> 4);
    irq_off();
    EXPECT_QUIET();
}

TLFS_PROGRAM_TEST(TL0596, .privileges = SYNIC_TIMERS | TLFS_ACCESS_APIC,
                  .features = TLFS_FEATURE_UNHALTED_TIMER)

REGISTER_TLFS_TEST(TL0596, test,
                   "Unhalted timer stops when it is disabled",
                   TLFS_SPEC_V6_0B, "12.6");
