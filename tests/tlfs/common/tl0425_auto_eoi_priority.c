/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 11.8 performs an implicit EOI at delivery, so lower priorities are not
 * blocked.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0425)
{
    synic_enable(PAGE(0));
    state->eoi = TLFS_EOI_NONE;
    wrmsr(MSR_SINT(1), SINT_AUTO_EOI | VECTOR_B);
    timer_start(0, 1, 0);
    EXPECT_INTERRUPTS(1);
    CHECK_EQ(apic_in_service(VECTOR_B), 0);
    /* No EOI was written, so this one arrives only because of AutoEOI. */
    self_ipi(VECTOR_A);
    EXPECT_INTERRUPTS(2);
    CHECK_EQ(state->vectors[1], VECTOR_A);
}

TLFS_PROGRAM_TEST(TL0425, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0425, test,
                   "AutoEOI interrupt of high priority lets a lower one in at once",
                   TLFS_SPEC_V6_0B, "11.8");
