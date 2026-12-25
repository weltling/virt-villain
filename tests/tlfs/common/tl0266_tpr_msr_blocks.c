/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 10.2.3 writes the APIC TPR register, which holds interrupts of lower
 * priority.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0266)
{
    apic_enable();
    wrmsr(MSR_TPR, VECTOR_A & 0xf0);
    self_ipi(VECTOR_A);
    EXPECT_QUIET();
    self_ipi(VECTOR_B);
    EXPECT_INTERRUPTS(1);
    CHECK_EQ(state->vectors[0], VECTOR_B);
    wrmsr(MSR_TPR, 0);
    EXPECT_INTERRUPTS(2);
    CHECK_EQ(state->vectors[1], VECTOR_A);
}

TLFS_PROGRAM_TEST(TL0266, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL0266, test, "TPR MSR blocks and releases interrupts of a lower priority class",
                   TLFS_SPEC_V6_0B, "10.2.3");
