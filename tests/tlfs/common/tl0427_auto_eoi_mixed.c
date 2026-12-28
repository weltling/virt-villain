/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.8 defines AutoEOI for each SINT separately. */
#include "tlfs/program.h"

TLFS_GUEST(TL0427)
{
    synic_enable(PAGE(0));
    state->eoi = TLFS_EOI_NONE;
    wrmsr(MSR_SINT(1), SINT_AUTO_EOI | VECTOR_A);
    wrmsr(MSR_SINT(2), VECTOR_B);
    timer_start(0, 1, 0);
    EXPECT_INTERRUPTS(1);
    timer_start(1, 2, 0);
    EXPECT_INTERRUPTS(2);
    CHECK_EQ(apic_in_service(VECTOR_A), 0);
    CHECK_EQ(apic_in_service(VECTOR_B), 1);
}

TLFS_PROGRAM_TEST(TL0427, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0427, test,
                   "Two SINTs with AutoEOI and without AutoEOI work together",
                   TLFS_SPEC_V6_0B, "11.8");
