/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.4 describes messages and events that the parent sends to a SINT. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)vp;
    (void)code;
    PARENT_EQ(parent_post(parent, 1, 1, HOST_MESSAGE_TYPE, 240), 0);
    PARENT_EQ(parent_signal(parent, 1, 2, 3), 0);
    return TEST_PASS;
}

TLFS_GUEST(TL0943)
{
    synic_enable(PAGE(vp));
    wrmsr(MSR_SIEFP, PAGE(2 + vp) | ENABLE);
    wrmsr(MSR_SINT(1), VECTOR_A);
    wrmsr(MSR_SINT(2), VECTOR_B);
    SYNC();
    if (vp == 0)
        PARENT_CALL(0);
    else
        EXPECT_INTERRUPTS(2);
    SYNC();
    CHECK_EQ(state->interrupts, 2 * vp);
    CHECK_EQ(message_type(SLOT(PAGE(vp), 1)), vp ? HOST_MESSAGE_TYPE : 0);
    CHECK_EQ(load(PAGE(2 + vp) + 512), vp ? 8 : 0);
}

TLFS_PROGRAM_TEST(TL0943, .vps = 2, .privileges = TLFS_ACCESS_SYNIC, .call = call)

REGISTER_TLFS_TEST(TL0943, test,
                   "Message and event to VP1 leave VP0 alone",
                   TLFS_SPEC_V6_0B, "11.4");
