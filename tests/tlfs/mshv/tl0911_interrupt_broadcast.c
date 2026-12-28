/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.5 describes virtual interrupts that the parent requests. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)vp;
    (void)code;
    PARENT_EQ(parent_assert(parent, INTERRUPT_FIXED, 0xff, VECTOR_A), 0);
    return TEST_PASS;
}

TLFS_GUEST(TL0911)
{
    apic_enable();
    SYNC();
    if (vp == 0)
        PARENT_CALL(0);
    EXPECT_INTERRUPTS(1);
}

TLFS_PROGRAM_TEST(TL0911, .vps = 2, .lapic = true, .call = call)

REGISTER_TLFS_TEST(TL0911, test,
                   "Physical broadcast reaches both VPs",
                   TLFS_SPEC_V6_0B, "10.5");
