/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.5 describes virtual interrupts that the parent requests. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)vp;
    (void)code;
    PARENT_EQ(parent_assert(parent, INTERRUPT_EXTERNAL, 1, VECTOR_A) != 0, 1);
    return TEST_PASS;
}

TLFS_GUEST(TL0906)
{
    PARENT_CALL(0);
}

TLFS_PROGRAM_TEST(TL0906, .lapic = true, .call = call)

REGISTER_TLFS_TEST(TL0906, test,
                   "External interrupt rejects a nonzero destination",
                   TLFS_SPEC_V6_0B, "10.5");
