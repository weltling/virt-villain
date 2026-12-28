/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.5 describes virtual interrupts that the parent requests. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)vp;
    (void)code;
    PARENT_EQ(parent_assert(parent, INTERRUPT_FIXED | INTERRUPT_LOGICAL, 0x22, VECTOR_A), 0);
    PARENT_EQ(parent_assert(parent, INTERRUPT_FIXED | INTERRUPT_LOGICAL, 0x23, VECTOR_B), 0);
    return TEST_PASS;
}

TLFS_GUEST(TL0910)
{
    enum { APIC_LDR = 0xd0, APIC_DFR = 0xe0 };
    /* Both VPs are members of cluster 2. */
    apic_enable();
    apic_write(APIC_DFR, 0x0fffffff);
    apic_write(APIC_LDR, 0x21000000 + (vp << 24));
    SYNC();
    if (vp == 0)
        PARENT_CALL(0);
    SYNC();
    EXPECT_INTERRUPTS(vp + 1);
    CHECK_EQ(state->vectors[0], VECTOR_B);
    CHECK_EQ(state->vectors[1], vp ? VECTOR_A : 0);
}

TLFS_PROGRAM_TEST(TL0910, .vps = 2, .lapic = true, .call = call)

REGISTER_TLFS_TEST(TL0910, test,
                   "Logical cluster destination reaches the listed VPs",
                   TLFS_SPEC_V6_0B, "10.5");
