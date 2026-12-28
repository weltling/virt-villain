/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 8.13 describes how the parent intercepts exceptions. */
#include "tlfs/parent.h"

static test_result_t prepare(struct tlfs_parent *parent)
{
    PARENT_EQ(parent_intercept(parent, INTERCEPT_EXCEPTION, ACCESS_EXECUTE, 14), 0);
    return TEST_PASS;
}

static test_result_t message(struct tlfs_parent *parent, unsigned vp,
                             const struct parent_message *message)
{
    PARENT_EQ(message->type, MESSAGE_EXCEPTION);
    PARENT_EQ(message->exception.vector, VECTOR_PF);
    PARENT_EQ(message->exception.parameter, parent->data->shared[0]);
    PARENT_EQ(message->exception.error_code, 0);
    /* Map the page and let the VP retry the instruction. */
    ((uint64_t *)parent_memory(parent, TLFS_STATE_PT))[5] = PAGE(0) | PTE_RW;
    ++parent->data->shared[1];
    (void)vp;
    return TEST_PASS;
}

TLFS_GUEST(TL0701)
{
    uint64_t value;
    store(PAGE(0), MARK(0));
    SHARED[0] = WINDOW(5) + 24;
    CHECK_FAULT(try_load(state, WINDOW(5) + 24, &value), 0);
    CHECK_EQ(value, 0);
    store(PAGE(0) + 24, MARK(1));
    map(5, 0);
    invlpg(WINDOW(5));
    CHECK_EQ(load(WINDOW(5) + 24), MARK(1));
    CHECK_EQ(SHARED[1], 2);
}

TLFS_PROGRAM_TEST(TL0701, .message = message, .prepare = prepare)

REGISTER_TLFS_TEST(TL0701, test,
                   "Page fault intercept reports the address and the retry succeeds",
                   TLFS_SPEC_V6_0B, "8.13");
