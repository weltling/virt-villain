/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.9 describes the pending interruption register. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)code;
    return parent_set(parent, vp, REG_PENDING_INTERRUPTION, PENDING(PENDING_INTERRUPT, VECTOR_A));
}

TLFS_GUEST(TL0839)
{
    apic_enable();
    irq_on();
    PARENT_CALL(0);
    irq_off();
    CHECK_EQ(state->interrupts, 1);
    CHECK_EQ(state->vectors[0], VECTOR_A);
}

TLFS_PROGRAM_TEST(TL0839, .lapic = true, .call = call)

REGISTER_TLFS_TEST(TL0839, test,
                   "Pending external interrupt is delivered on resume",
                   TLFS_SPEC_V6_0B, "7.9");
