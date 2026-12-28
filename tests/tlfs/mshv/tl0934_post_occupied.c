/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.4 describes messages and events that the parent sends to a SINT. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    /* The direct call has no queue. It may fail while the slot is used. */
    uint16_t status = parent_post(parent, vp, 1, HOST_MESSAGE_TYPE + code, 240);
    if (!code)
        PARENT_EQ(status, 0);
    return TEST_PASS;
}

TLFS_GUEST(TL0934)
{
    SETUP_SINT1();
    PARENT_CALL(0);
    EXPECT_INTERRUPTS(1);
    PARENT_CALL(1);
    EXPECT_QUIET();
    /* The first message is still complete. */
    CHECK_EQ(message_type(SLOT(PAGE(0), 1)), HOST_MESSAGE_TYPE);
    store32(SLOT(PAGE(0), 1), 0);
    wrmsr(MSR_EOM, 0);
    PARENT_CALL(1);
    WAIT(message_type(SLOT(PAGE(0), 1)) == HOST_MESSAGE_TYPE + 1);
}

TLFS_PROGRAM_TEST(TL0934, .privileges = TLFS_ACCESS_SYNIC, .call = call)

REGISTER_TLFS_TEST(TL0934, test,
                   "Message from the parent does not replace a message in its slot",
                   TLFS_SPEC_V6_0B, "11.4");
