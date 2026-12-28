/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 8.13 describes how the parent intercepts exceptions. */
#include "tlfs/parent.h"

enum { REPORTED = 0x100 };

static test_result_t prepare(struct tlfs_parent *parent)
{
    PARENT_EQ(parent_intercept(parent, INTERCEPT_EXCEPTION, ACCESS_EXECUTE, 11), 0);
    return TEST_PASS;
}

static test_result_t fault_result(struct tlfs_parent *parent, unsigned vp, uint32_t fault)
{
    struct tlfs_state *state = &parent->data->vp[vp];
    uint64_t resume = state->resume;
    state->fault = fault;
    state->resume = 0;
    return parent_set(parent, vp, MSHV_RIP, resume);
}

static test_result_t message(struct tlfs_parent *parent, unsigned vp,
                             const struct parent_message *message)
{
    PARENT_EQ(message->type, MESSAGE_EXCEPTION);
    PARENT_EQ(message->exception.vector, 11);
    PARENT_EQ(message->exception.error_code_valid & 1, 1);
    PARENT_EQ(message->exception.error_code, VECTOR_GP * 8 + 3);
    /* The first exception is dropped together with the second one. */
    PARENT_TRY(parent_set(parent, vp, REG_PENDING_INTERRUPTION, 0));
    ++parent->data->shared[0];
    return fault_result(parent, vp, REPORTED);
}

TLFS_GUEST(TL0708)
{
    /* The gate of #GP is not present, so its delivery raises #NP. */
    const uint64_t gate = TLFS_STATE_IDT + 16 * VECTOR_GP;
    uint64_t entry = load(gate), value;
    store(gate, entry & ~(UINT64_C(1) << 47));
    CHECK_EQ(try_load(state, UINT64_C(1) << 62, &value), REPORTED);
    store(gate, entry);
    CHECK_EQ(SHARED[0], 1);
}

TLFS_PROGRAM_TEST(TL0708, .message = message, .prepare = prepare)

REGISTER_TLFS_TEST(TL0708, test,
                   "Nested exception is intercepted before it becomes a double fault",
                   TLFS_SPEC_V6_0B, "8.13");
