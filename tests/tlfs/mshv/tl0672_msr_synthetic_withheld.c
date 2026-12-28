/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 8.10 describes how the parent intercepts MSR accesses. */
#include "tlfs/parent.h"

static test_result_t prepare(struct tlfs_parent *parent)
{
    PARENT_EQ(parent_intercept(parent, INTERCEPT_MSR, ACCESS_READ | ACCESS_WRITE, 0), 0);
    return TEST_PASS;
}

static test_result_t message(struct tlfs_parent *parent, unsigned vp,
                             const struct parent_message *message)
{
    PARENT_EQ(message->type, MESSAGE_MSR);
    PARENT_EQ(message->msr.msr, MSR_CLOCK);
    ++parent->data->shared[0];
    PARENT_TRY(parent_set(parent, vp, MSHV_RAX, 0x1234));
    PARENT_TRY(parent_set(parent, vp, MSHV_RDX, 0));
    return parent_skip(parent, vp, message);
}

TLFS_GUEST(TL0672)
{
    CHECK_EQ(rdmsr(MSR_CLOCK), 0x1234);
    CHECK_EQ(SHARED[0], 1);
}

TLFS_PROGRAM_TEST(TL0672, .withheld = TLFS_ACCESS_CLOCK, .message = message, .prepare = prepare)

REGISTER_TLFS_TEST(TL0672, test,
                   "Synthetic MSR without its privilege is intercepted",
                   TLFS_SPEC_V6_0B, "8.10");
