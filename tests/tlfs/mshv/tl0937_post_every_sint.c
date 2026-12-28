/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.4 describes messages and events that the parent sends to a SINT. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    PARENT_EQ(parent_post(parent, vp, code, HOST_MESSAGE_TYPE, 240), 0);
    return TEST_PASS;
}

TLFS_GUEST(TL0937)
{
    synic_enable(PAGE(0));
    for (unsigned sint = 0; sint < 16; ++sint) {
        wrmsr(MSR_SINT(sint), VECTOR_A + sint);
        PARENT_CALL(sint);
        EXPECT_INTERRUPTS(sint + 1);
        CHECK_EQ(message_type(SLOT(PAGE(0), sint)), HOST_MESSAGE_TYPE);
        CHECK_EQ(MESSAGE_SIZE(SLOT(PAGE(0), sint)), 240);
        CHECK_EQ(state->vectors[sint], VECTOR_A + sint);
    }
}

TLFS_PROGRAM_TEST(TL0937, .privileges = TLFS_ACCESS_SYNIC, .call = call)

REGISTER_TLFS_TEST(TL0937, test,
                   "Messages reach every SINT from 0 to 15",
                   TLFS_SPEC_V6_0B, "11.4");
