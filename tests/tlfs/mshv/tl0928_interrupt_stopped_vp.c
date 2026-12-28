/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.5 describes virtual interrupts that the parent requests. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)vp;
    (void)code;
    PARENT_EQ(parent_assert(parent, INTERRUPT_FIXED, 0, VECTOR_A), 0);
    /* The VP cannot take the interrupt before it continues. */
    usleep(10000);
    PARENT_EQ(parent->data->vp[0].interrupts, 0);
    return TEST_PASS;
}

TLFS_GUEST(TL0928)
{
    apic_enable();
    irq_on();
    PARENT_CALL(0);
    WAIT(state->interrupts == 1);
    irq_off();
    CHECK_EQ(state->vectors[0], VECTOR_A);
}

TLFS_PROGRAM_TEST(TL0928, .lapic = true, .call = call)

REGISTER_TLFS_TEST(TL0928, test,
                   "Interrupt to a VP that waits in an intercept is delivered after resume",
                   TLFS_SPEC_V6_0B, "10.5");
