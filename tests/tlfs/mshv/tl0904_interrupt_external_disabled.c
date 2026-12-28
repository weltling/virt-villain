/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.3 describes virtual interrupts that the parent requests. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)vp;
    (void)code;
    PARENT_EQ(parent_assert(parent, INTERRUPT_EXTERNAL, 0, VECTOR_A), 0);
    return TEST_PASS;
}

TLFS_GUEST(TL0904)
{
    apic_write(APIC_SPURIOUS, 0xff);
    PARENT_CALL(0);
    EXPECT_INTERRUPTS(1);
    CHECK_EQ(state->vectors[0], VECTOR_A);
}

TLFS_PROGRAM_TEST(TL0904, .lapic = true, .call = call)

REGISTER_TLFS_TEST(TL0904, test,
                   "External interrupt works with the APIC software disabled",
                   TLFS_SPEC_V6_0B, "10.3");
