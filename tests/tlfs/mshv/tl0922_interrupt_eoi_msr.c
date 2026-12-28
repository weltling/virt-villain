/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.3 describes virtual interrupts that the parent requests. */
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

TLFS_GUEST(TL0922)
{
    apic_enable();
    state->eoi = TLFS_EOI_MSR;
    for (uint32_t i = 1; i <= 10; ++i) {
        PARENT_CALL(1);
        EXPECT_INTERRUPTS(i);
        CHECK_EQ(SHARED[0], i);
    }
}

TLFS_PROGRAM_TEST(TL0922, .lapic = true, .privileges = TLFS_ACCESS_APIC, .message = message,
                  .call = call)

REGISTER_TLFS_TEST(TL0922, test,
                   "EOI MSR write of a level interrupt also sends the EOI message",
                   TLFS_SPEC_V6_0B, "10.3");
