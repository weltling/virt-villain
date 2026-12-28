/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.9 holds an interruption pending when its delivery causes an intercept. */
#include "tlfs/parent.h"

static test_result_t message(struct tlfs_parent *parent, unsigned vp,
                             const struct parent_message *message)
{
    PARENT_EQ(message->type, MESSAGE_UNMAPPED_GPA);
    PARENT_EQ(message->memory.gpa / TLFS_STATE_PAGE, NO_RAM(0) / TLFS_STATE_PAGE);
    PARENT_EQ(message->header.execution_state & STATE_INTERRUPTION_PENDING,
              STATE_INTERRUPTION_PENDING);
    uint64_t pending;
    PARENT_TRY(parent_get(parent, vp, REG_PENDING_INTERRUPTION, &pending));
    PARENT_EQ(pending & 1, 1);
    PARENT_EQ(pending >> 16 & 0xffff, VECTOR_A);
    ++parent->data->shared[0];
    PARENT_EQ(parent_map(parent, NO_RAM(0), ACCESS_READ | ACCESS_WRITE) != NULL, 1);
    return TEST_PASS;
}

TLFS_GUEST(TL0734)
{
    /* The first interrupt stack table entry moves to a GPA without RAM. */
    const uint64_t entry = TLFS_STATE_TSS + 36;
    uint64_t stack = load(entry);
    apic_enable();
    self_ipi(VECTOR_A);
    store(entry, NO_RAM(1));
    EXPECT_INTERRUPTS(1);
    store(entry, stack);
    CHECK_EQ(state->vectors[0], VECTOR_A);
    CHECK_EQ(SHARED[0], 1);
}

TLFS_PROGRAM_TEST(TL0734, .lapic = true, .message = message)

REGISTER_TLFS_TEST(TL0734, test,
                   "Interrupt that hits an unmapped stack stays pending until it is resolved",
                   TLFS_SPEC_V6_0B, "7.9");
