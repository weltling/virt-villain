/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 8.10 describes how the parent intercepts MSR accesses. */
#include "tlfs/parent.h"

enum { UNKNOWN_MSR = 0x12345 };

static test_result_t prepare(struct tlfs_parent *parent)
{
    PARENT_EQ(parent_intercept(parent, INTERCEPT_MSR, ACCESS_READ | ACCESS_WRITE, 0), 0);
    return TEST_PASS;
}

static test_result_t message(struct tlfs_parent *parent, unsigned vp,
                             const struct parent_message *message)
{
    unsigned write = (unsigned)parent->data->shared[0]++;
    PARENT_EQ(message->type, MESSAGE_MSR);
    PARENT_EQ(message->msr.msr, UNKNOWN_MSR);
    PARENT_EQ(message->header.intercept_access_type, write);
    if (write) {
        PARENT_EQ((uint32_t)message->msr.rax, (uint32_t)MARK(2));
        PARENT_EQ((uint32_t)message->msr.rdx, MARK(2) >> 32);
    } else {
        PARENT_TRY(parent_set(parent, vp, MSHV_RAX, (uint32_t)MARK(1)));
        PARENT_TRY(parent_set(parent, vp, MSHV_RDX, MARK(1) >> 32));
    }
    return parent_skip(parent, vp, message);
}

TLFS_GUEST(TL0666)
{
    CHECK_EQ(rdmsr(UNKNOWN_MSR), MARK(1));
    CHECK_EQ(SHARED[0], 1);
    wrmsr(UNKNOWN_MSR, MARK(2));
    CHECK_EQ(SHARED[0], 2);
}

TLFS_PROGRAM_TEST(TL0666, .message = message, .prepare = prepare)

REGISTER_TLFS_TEST(TL0666, test,
                   "Access to an unknown MSR reports its number and value to the parent",
                   TLFS_SPEC_V6_0B, "8.10");
