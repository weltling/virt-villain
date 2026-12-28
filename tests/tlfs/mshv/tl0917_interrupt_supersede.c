/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.5 describes virtual interrupts that the parent requests. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)vp;
    PARENT_EQ(parent_assert(parent, INTERRUPT_FIXED | INTERRUPT_LEVEL, 0,
                            code ? VECTOR_B : VECTOR_A), 0);
    return TEST_PASS;
}

static test_result_t message(struct tlfs_parent *parent, unsigned vp,
                             const struct parent_message *message)
{
    /* The EOI of a level interrupt sends a message. */
    PARENT_EQ(message->type, MESSAGE_EOI);
    (void)parent;
    (void)vp;
    return TEST_PASS;
}

TLFS_GUEST(TL0917)
{
    apic_enable();
    PARENT_CALL(0);
    WAIT(apic_pending(VECTOR_A));
    /* The second request replaces the first one, which nobody acknowledged. */
    PARENT_CALL(1);
    WAIT(apic_pending(VECTOR_B));
    CHECK_EQ(apic_pending(VECTOR_A), 0);
    EXPECT_INTERRUPTS(1);
    CHECK_EQ(state->vectors[0], VECTOR_B);
}

TLFS_PROGRAM_TEST(TL0917, .lapic = true, .message = message, .call = call)

REGISTER_TLFS_TEST(TL0917, test,
                   "Level interrupt asserted again uses the new vector",
                   TLFS_SPEC_V6_0B, "10.5");
