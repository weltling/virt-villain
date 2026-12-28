/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.10 describes messages and events that the parent sends to a SINT. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)code;
    PARENT_EQ(parent_post(parent, vp, 1, HOST_MESSAGE_TYPE, 0), 0);
    return TEST_PASS;
}

TLFS_GUEST(TL0945)
{
    SETUP_SINT1();
    PARENT_CALL(0);
    EXPECT_INTERRUPTS(1);
    CHECK_EQ(message_type(SLOT(PAGE(0), 1)), HOST_MESSAGE_TYPE);
    CHECK_EQ(MESSAGE_SIZE(SLOT(PAGE(0), 1)), 0);
    CHECK_EQ(load(SLOT(PAGE(0), 1) + 8), HOST_MESSAGE_PORT);
}

TLFS_PROGRAM_TEST(TL0945, .privileges = TLFS_ACCESS_SYNIC, .call = call)

REGISTER_TLFS_TEST(TL0945, test,
                   "Message with zero payload arrives with size zero",
                   TLFS_SPEC_V6_0B, "11.10");
