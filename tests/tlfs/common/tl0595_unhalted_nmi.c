/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.6 defines the timer that runs only while the VP is not halted. */
#include "tlfs/program.h"

TLFS_GUEST(TL0595)
{
    enum { UNHALTED_ENABLE = 1 << 8 };
    apic_enable();
    wrmsr(MSR_UNHALTED_COUNT, 5 * MS);
    wrmsr(MSR_UNHALTED_CONFIG, UNHALTED_ENABLE | 2);
    WAIT(state->nmis >= 2);
    wrmsr(MSR_UNHALTED_CONFIG, 0);
    CHECK_EQ(state->interrupts, 0);
}

TLFS_PROGRAM_TEST(TL0595, .privileges = SYNIC_TIMERS | TLFS_ACCESS_APIC,
                  .features = TLFS_FEATURE_UNHALTED_TIMER)

REGISTER_TLFS_TEST(TL0595, test,
                   "Unhalted timer with vector 2 sends an NMI",
                   TLFS_SPEC_V6_0B, "12.6");
