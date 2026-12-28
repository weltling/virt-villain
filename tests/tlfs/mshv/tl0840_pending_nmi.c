/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.9 describes the pending interruption register. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)code;
    return parent_set(parent, vp, REG_PENDING_INTERRUPTION, PENDING(PENDING_NMI, 2));
}

TLFS_GUEST(TL0840)
{
    PARENT_CALL(0);
    CHECK_EQ(state->nmis, 1);
    PARENT_CALL(0);
    CHECK_EQ(state->nmis, 2);
}

TLFS_PROGRAM_TEST(TL0840, .call = call)

REGISTER_TLFS_TEST(TL0840, test,
                   "Pending NMI is delivered on resume",
                   TLFS_SPEC_V6_0B, "7.9");
