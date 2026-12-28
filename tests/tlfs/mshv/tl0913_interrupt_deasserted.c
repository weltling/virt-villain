/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.3 describes virtual interrupts that the parent requests. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)vp;
    PARENT_EQ(parent_assert(parent, INTERRUPT_FIXED | INTERRUPT_LEVEL, 0,
                            code ? INTERRUPT_NO_VECTOR : VECTOR_A), 0);
    return TEST_PASS;
}

TLFS_GUEST(TL0913)
{
    apic_enable();
    PARENT_CALL(0);
    WAIT(apic_pending(VECTOR_A));
    PARENT_CALL(1);
    CHECK_EQ(apic_pending(VECTOR_A), 0);
    EXPECT_QUIET();
}

TLFS_PROGRAM_TEST(TL0913, .lapic = true, .call = call)

REGISTER_TLFS_TEST(TL0913, test,
                   "Deasserted level interrupt leaves the IRR",
                   TLFS_SPEC_V6_0B, "10.3");
