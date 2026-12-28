/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 5.1 describes accesses to GPAs that are not mapped or that lack access. */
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

static test_result_t message(struct tlfs_parent *parent, unsigned vp,
                             const struct parent_message *message)
{
    enum { GVA_VALID = 1 };
    volatile uint64_t *shared = parent->data->shared;
    PARENT_EQ(message->type, MESSAGE_UNMAPPED_GPA);
    PARENT_EQ(message->header.intercept_access_type, shared[1]);
    PARENT_EQ(message->memory.gpa, shared[0]);
    PARENT_EQ(message->memory.access_info & GVA_VALID, GVA_VALID);
    PARENT_EQ(message->memory.gva, shared[2] ? shared[2] : shared[0]);
    ++shared[3];
    return fault_result(parent, vp, REPORTED);
}

TLFS_GUEST(TL0712)
{
    uint64_t value;
    SHARED[0] = NO_RAM(0) + 0x128;
    SHARED[1] = 0;
    CHECK_EQ(try_load(state, NO_RAM(0) + 0x128, &value), REPORTED);
    SHARED[1] = 1;
    CHECK_EQ(try_store(state, NO_RAM(0) + 0x128, 0), REPORTED);
    SHARED[1] = 2;
    CHECK_EQ(try_call(state, NO_RAM(0) + 0x128), REPORTED);
    /* The message holds both the virtual and the physical address. */
    map(3, NO_RAM(0) | PTE_RW);
    SHARED[1] = 0;
    SHARED[2] = WINDOW(3) + 0x128;
    CHECK_EQ(try_load(state, WINDOW(3) + 0x128, &value), REPORTED);
    CHECK_EQ(SHARED[3], 4);
}

TLFS_PROGRAM_TEST(TL0712, .message = message)

REGISTER_TLFS_TEST(TL0712, test,
                   "Access to an unmapped GPA reports the access type and both addresses",
                   TLFS_SPEC_V6_0B, "5.1");
