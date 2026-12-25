/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.3 allows the guest to enable and disable the EOI assist at any time. */
#include "tlfs/program.h"

TLFS_GUEST(TL0274)
{
    apic_enable();
    state->eoi = TLFS_EOI_NONE;
    self_ipi(VECTOR_B);
    EXPECT_INTERRUPTS(1);
    ENABLE_ASSIST();
    self_ipi(VECTOR_A);
    EXPECT_QUIET();
    store32(PAGE(0), 0);
    wrmsr(MSR_EOI, 0);
    EXPECT_INTERRUPTS(2);
    wrmsr(MSR_ASSIST, PAGE(0));
    wrmsr(MSR_EOI, 0);
    self_ipi(VECTOR_A);
    EXPECT_INTERRUPTS(3);
    CHECK_EQ(state->vectors[2], VECTOR_A);
}

TLFS_PROGRAM_TEST(TL0274, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL0274, test,
                   "Enabling and disabling the assist during service loses no interrupt",
                   TLFS_SPEC_V6_0B, "10.3");
