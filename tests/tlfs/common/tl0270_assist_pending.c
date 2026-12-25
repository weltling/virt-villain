/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 10.3 does not set No EOI Required while a lower priority interrupt is
 * pending.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0270)
{
    apic_enable();
    ENABLE_ASSIST();
    state->eoi = TLFS_EOI_NONE;
    self_ipi(VECTOR_A);
    self_ipi(VECTOR_B);
    EXPECT_INTERRUPTS(1);
    CHECK_EQ(state->vectors[0], VECTOR_B);
    CHECK_EQ(NO_EOI_REQUIRED(), 0);
    wrmsr(MSR_EOI, 0);
    EXPECT_INTERRUPTS(2);
}

TLFS_PROGRAM_TEST(TL0270, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL0270, test,
                   "No EOI Required is clear while a lower priority interrupt is pending",
                   TLFS_SPEC_V6_0B, "10.3");
