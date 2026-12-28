/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.9 describes the pending interruption register. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)code;
    return parent_set(parent, vp, REG_PENDING_INTERRUPTION, 0xd0006);
}

TLFS_GUEST(TL0846)
{
    /* All fields except the pending bit describe #GP. */
    PARENT_CALL(0);
    delay(QUIET);
    CHECK_EQ(state->interrupts, 0);
    CHECK_EQ(state->nmis, 0);
}

TLFS_PROGRAM_TEST(TL0846, .call = call)

REGISTER_TLFS_TEST(TL0846, test,
                   "Clear pending bit makes the other fields irrelevant",
                   TLFS_SPEC_V6_0B, "7.9");
