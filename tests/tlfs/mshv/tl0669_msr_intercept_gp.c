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
    PARENT_EQ(message->type, MESSAGE_MSR);
    ++parent->data->shared[0];
    return parent_set(parent, vp, REG_PENDING_INTERRUPTION,
                      PENDING(PENDING_EXCEPTION, VECTOR_GP) | PENDING_ERROR_CODE(0));
}

TLFS_GUEST(TL0669)
{
    uint64_t value;
    CHECK_GP(try_rdmsr(state, UNKNOWN_MSR, &value));
    CHECK_EQ(state->fault_code, 0);
    CHECK_GP(try_wrmsr(state, UNKNOWN_MSR, 0));
    CHECK_EQ(SHARED[0], 2);
}

TLFS_PROGRAM_TEST(TL0669, .message = message, .prepare = prepare)

REGISTER_TLFS_TEST(TL0669, test,
                   "#GP injected by the parent reaches the guest handler",
                   TLFS_SPEC_V6_0B, "8.10");
