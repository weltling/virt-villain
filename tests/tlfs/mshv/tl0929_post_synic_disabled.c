/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.11 describes messages and events that the parent sends to a SINT. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)code;
    uint16_t event = parent_signal(parent, vp, 1, HOST_EVENT_FLAG);
    uint16_t message = parent_post(parent, vp, 1, HOST_MESSAGE_TYPE, 240);
    PARENT_EQ(event, INVALID_SYNIC_STATE);
    PARENT_EQ(message, INVALID_SYNIC_STATE);
    return TEST_PASS;
}

TLFS_GUEST(TL0929)
{
    apic_enable();
    wrmsr(MSR_SCONTROL, 0);
    wrmsr(MSR_SINT(1), VECTOR_A);
    wrmsr(MSR_SIMP, PAGE(0) | ENABLE);
    wrmsr(MSR_SIEFP, PAGE(1) | ENABLE);
    PARENT_CALL(0);
    EXPECT_QUIET();
}

TLFS_PROGRAM_TEST(TL0929, .privileges = TLFS_ACCESS_SYNIC, .call = call)

REGISTER_TLFS_TEST(TL0929, test,
                   "Message and event to a disabled SynIC return INVALID_SYNIC_STATE",
                   TLFS_SPEC_V6_0B, "11.11");
