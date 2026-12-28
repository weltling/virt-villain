/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 8.13 describes how the parent intercepts exceptions. */
#include "tlfs/parent.h"

static test_result_t prepare(struct tlfs_parent *parent)
{
    PARENT_EQ(parent_intercept(parent, INTERCEPT_EXCEPTION, ACCESS_EXECUTE, 13), 0);
    return TEST_PASS;
}

static test_result_t message(struct tlfs_parent *parent, unsigned vp,
                             const struct parent_message *message)
{
    PARENT_EQ(message->type, MESSAGE_EXCEPTION);
    PARENT_EQ(message->exception.vector, VECTOR_GP);
    ++parent->data->shared[0];
    return parent_set(parent, vp, REG_PENDING_INTERRUPTION,
                      PENDING(PENDING_EXCEPTION, VECTOR_GP) |
                      PENDING_ERROR_CODE(message->exception.error_code));
}

TLFS_GUEST(TL0703)
{
    uint64_t value;
    CHECK_FAULT(try_load(state, UINT64_C(1) << 62, &value), VECTOR_GP);
    CHECK_EQ(state->fault_code, 0);
    CHECK_EQ(SHARED[0], 1);
    /* Other vectors go to the guest directly. */
    CHECK_FAULT(try_load(state, WINDOW(5), &value), VECTOR_PF);
    CHECK_EQ(SHARED[0], 1);
}

TLFS_PROGRAM_TEST(TL0703, .message = message, .prepare = prepare)

REGISTER_TLFS_TEST(TL0703, test,
                   "Exception reflected by the parent reaches the guest handler",
                   TLFS_SPEC_V6_0B, "8.13");
