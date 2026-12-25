/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 12.6 interrupts periodically while the VP executes and sets a flag in the VP
 * assist page.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0244)
{
    enum { EXPIRED = 56, UNHALTED_ENABLE = 1 << 8 };
    apic_enable();
    wrmsr(MSR_ASSIST, PAGE(0) | ENABLE);
    wrmsr(MSR_UNHALTED_COUNT, 5 * MS);
    wrmsr(MSR_UNHALTED_CONFIG, UNHALTED_ENABLE | VECTOR_B);
    for (unsigned i = 1; i <= 2; ++i) {
        irq_on();
        WAIT(state->interrupts >= i);
        irq_off();
        CHECK_NE(load32(PAGE(0) + EXPIRED) & 0xff, 0);
        store32(PAGE(0) + EXPIRED, 0);
    }
    wrmsr(MSR_UNHALTED_CONFIG, 0);
}

TLFS_PROGRAM_TEST(TL0244, .privileges = SYNIC_TIMERS | TLFS_ACCESS_APIC,
                  .features = TLFS_FEATURE_UNHALTED_TIMER)

REGISTER_TLFS_TEST(TL0244, test, "Time unhalted timer interrupts and sets its VP assist flag",
                   TLFS_SPEC_V6_0B, "12.6");
