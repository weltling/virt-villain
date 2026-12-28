/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.5 describes virtual interrupts that the parent requests. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)vp;
    (void)code;
    PARENT_EQ(parent_assert(parent, INTERRUPT_NMI, 0, 0), 0);
    return TEST_PASS;
}

TLFS_GUEST(TL0900)
{
    PARENT_CALL(0);
    WAIT(state->nmis == 1);
    CHECK_EQ(state->interrupts, 0);
}

TLFS_PROGRAM_TEST(TL0900, .lapic = true, .call = call)

REGISTER_TLFS_TEST(TL0900, test,
                   "NMI reaches the VP with interrupts disabled",
                   TLFS_SPEC_V6_0B, "10.5");
