/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.5 describes virtual interrupts that the parent requests. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)vp;
    (void)code;
    PARENT_EQ(parent_assert(parent, INTERRUPT_FIXED, 0x77, VECTOR_A) != 0, 1);
    return TEST_PASS;
}

TLFS_GUEST(TL0912)
{
    apic_enable();
    PARENT_CALL(0);
    EXPECT_QUIET();
}

TLFS_PROGRAM_TEST(TL0912, .lapic = true, .call = call)

REGISTER_TLFS_TEST(TL0912, test,
                   "Unknown destination gives an error",
                   TLFS_SPEC_V6_0B, "10.5");
