/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.5 describes virtual interrupts that the parent requests. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)vp;
    PARENT_EQ(parent_assert(parent, INTERRUPT_FIXED | (code ? INTERRUPT_LEVEL : 0), 0, VECTOR_A),
              0);
    return TEST_PASS;
}

static test_result_t message(struct tlfs_parent *parent, unsigned vp,
                             const struct parent_message *message)
{
    PARENT_EQ(message->type, MESSAGE_EOI);
    PARENT_EQ(message->eoi.vp_index, vp);
    PARENT_EQ(message->eoi.vector, VECTOR_A);
    ++parent->data->shared[0];
    return TEST_PASS;
}

TLFS_GUEST(TL0898)
{
    apic_enable();
    PARENT_CALL(1);
    WAIT(apic_pending(VECTOR_A));
    CHECK_EQ(apic_read(APIC_TMR(VECTOR_A)) & APIC_BIT(VECTOR_A), APIC_BIT(VECTOR_A));
    EXPECT_INTERRUPTS(1);
    CHECK_EQ(SHARED[0], 1);
    PARENT_CALL(0);
    WAIT(apic_pending(VECTOR_A));
    CHECK_EQ(apic_read(APIC_TMR(VECTOR_A)) & APIC_BIT(VECTOR_A), 0);
    EXPECT_INTERRUPTS(2);
    /* Only the EOI of a level interrupt sends a message. */
    CHECK_EQ(SHARED[0], 1);
}

TLFS_PROGRAM_TEST(TL0898, .lapic = true, .message = message, .call = call)

REGISTER_TLFS_TEST(TL0898, test,
                   "Only a level interrupt sets the TMR and sends an EOI message",
                   TLFS_SPEC_V6_0B, "10.5");
