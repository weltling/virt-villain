/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 10.3 clears No EOI Required when a lower priority interrupt is requested
 * later.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0271)
{
    apic_enable();
    ENABLE_ASSIST();
    state->eoi = TLFS_EOI_NONE;
    self_ipi(VECTOR_B);
    EXPECT_INTERRUPTS(1);
    self_ipi(VECTOR_A);
    delay(QUIET);
    CHECK_EQ(NO_EOI_REQUIRED(), 0);
    wrmsr(MSR_EOI, 0);
    EXPECT_INTERRUPTS(2);
    CHECK_EQ(state->vectors[1], VECTOR_A);
}

TLFS_PROGRAM_TEST(TL0271, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL0271, test, "Lower priority request during service clears No EOI Required",
                   TLFS_SPEC_V6_0B, "10.3");
