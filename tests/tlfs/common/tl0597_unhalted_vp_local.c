/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.6 defines the timer that runs only while the VP is not halted. */
#include "tlfs/program.h"

TLFS_GUEST(TL0597)
{
    enum { UNHALTED_ENABLE = 1 << 8 };
    apic_enable();
    CHECK_EQ(rdmsr(MSR_UNHALTED_CONFIG), 0);
    SYNC();
    if (vp == 1) {
        wrmsr(MSR_UNHALTED_COUNT, 2 * MS);
        wrmsr(MSR_UNHALTED_CONFIG, UNHALTED_ENABLE | VECTOR_B);
    }
    SYNC();
    CHECK_EQ(rdmsr(MSR_UNHALTED_CONFIG) & UNHALTED_ENABLE, vp ? UNHALTED_ENABLE : 0);
    irq_on();
    if (vp == 1)
        WAIT(state->interrupts >= 5);
    irq_off();
    SYNC();
    if (vp == 1)
        wrmsr(MSR_UNHALTED_CONFIG, 0);
    else
        EXPECT_QUIET();
}

TLFS_PROGRAM_TEST(TL0597, .vps = 2, .privileges = SYNIC_TIMERS | TLFS_ACCESS_APIC,
                  .features = TLFS_FEATURE_UNHALTED_TIMER)

REGISTER_TLFS_TEST(TL0597, test,
                   "Unhalted timer is separate for each VP",
                   TLFS_SPEC_V6_0B, "12.6");
