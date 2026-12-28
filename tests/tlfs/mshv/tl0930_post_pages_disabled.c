/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.11 describes messages and events that the parent sends to a SINT. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    if (!code)
        PARENT_EQ(parent_post(parent, vp, 1, HOST_MESSAGE_TYPE, 240), INVALID_SYNIC_STATE);
    PARENT_EQ(parent_signal(parent, vp, 1, HOST_EVENT_FLAG), INVALID_SYNIC_STATE);
    return TEST_PASS;
}

TLFS_GUEST(TL0930)
{
    synic_enable(PAGE(0));
    wrmsr(MSR_SIMP, 0);
    wrmsr(MSR_SINT(1), VECTOR_A);
    PARENT_CALL(0);
    wrmsr(MSR_SIEFP, PAGE(1) | ENABLE);
    wrmsr(MSR_SINT(1), SINT_MASKED | VECTOR_A);
    PARENT_CALL(1);
    EXPECT_QUIET();
}

TLFS_PROGRAM_TEST(TL0930, .privileges = TLFS_ACCESS_SYNIC, .call = call)

REGISTER_TLFS_TEST(TL0930, test,
                   "Disabled SIM and SIEF pages and a masked SINT return INVALID_SYNIC_STATE",
                   TLFS_SPEC_V6_0B, "11.11");
