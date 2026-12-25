/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 10.2.3 writes the APIC EOI register, which releases interrupts of lower
 * priority.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0260)
{
    apic_enable();
    state->eoi = TLFS_EOI_NONE;
    self_ipi(VECTOR_B);
    EXPECT_INTERRUPTS(1);
    self_ipi(VECTOR_A);
    EXPECT_QUIET();
    wrmsr(MSR_EOI, 0);
    EXPECT_INTERRUPTS(2);
    CHECK_EQ(state->vectors[1], VECTOR_A);
}

TLFS_PROGRAM_TEST(TL0260, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL0260, test, "EOI MSR write lets a pending lower priority interrupt in",
                   TLFS_SPEC_V6_0B, "10.2.3");
