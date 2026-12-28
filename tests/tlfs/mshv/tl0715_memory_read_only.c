/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 5.2 describes accesses to GPAs that are not mapped or that lack access. */
#include "tlfs/parent.h"

enum { REPORTED = 0x100 };

static test_result_t fault_result(struct tlfs_parent *parent, unsigned vp, uint32_t fault)
{
    struct tlfs_state *state = &parent->data->vp[vp];
    uint64_t resume = state->resume;
    state->fault = fault;
    state->resume = 0;
    return parent_set(parent, vp, MSHV_RIP, resume);
}

static test_result_t prepare(struct tlfs_parent *parent)
{
    PARENT_EQ(parent_map(parent, NO_RAM(0), ACCESS_READ) != NULL, 1);
    return TEST_PASS;
}

static test_result_t message(struct tlfs_parent *parent, unsigned vp,
                             const struct parent_message *message)
{
    volatile uint64_t *shared = parent->data->shared;
    PARENT_EQ(message->type, MESSAGE_GPA_INTERCEPT);
    PARENT_EQ(message->header.intercept_access_type, shared[1]);
    PARENT_EQ(message->memory.gpa, NO_RAM(0));
    ++shared[3];
    return fault_result(parent, vp, REPORTED);
}

TLFS_GUEST(TL0715)
{
    CHECK_EQ(load(NO_RAM(0)), 0);
    SHARED[1] = 1;
    CHECK_EQ(try_store(state, NO_RAM(0), MARK(0)), REPORTED);
    CHECK_EQ(load(NO_RAM(0)), 0);
    state->fault = 0;
    TRY("lock xaddq %[value], (%[address])", :: [value] "r"(UINT64_C(1)),
        [address] "r"(NO_RAM(0)), TRY_INPUT : "r11", "memory", "cc");
    CHECK_EQ(state->fault, REPORTED);
    CHECK_EQ(load(NO_RAM(0)), 0);
    SHARED[1] = 2;
    CHECK_EQ(try_call(state, NO_RAM(0)), REPORTED);
    CHECK_EQ(SHARED[3], 3);
}

TLFS_PROGRAM_TEST(TL0715, .message = message, .prepare = prepare)

REGISTER_TLFS_TEST(TL0715, test,
                   "Write to and execution of a read only GPA report a violation",
                   TLFS_SPEC_V6_0B, "5.2");
