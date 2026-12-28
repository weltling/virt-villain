/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.9 describes the interrupt state register. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    enum { NMI_MASKED = 2 };
    if (code >= 2)
        return parent_set(parent, vp, REG_INTERRUPT_STATE, code == 2 ? NMI_MASKED : 0);
    uint64_t interrupt_state;
    PARENT_TRY(parent_get(parent, vp, REG_INTERRUPT_STATE, &interrupt_state));
    PARENT_EQ(interrupt_state & NMI_MASKED, code ? NMI_MASKED : 0);
    ++parent->data->shared[0];
    return TEST_PASS;
}

TLFS_HANDLER(TL0850)
{
    PARENT_CALL(1);
}

TLFS_GUEST(TL0850)
{
    enum { SELF_NMI = 0x44400 };
    apic_enable();
    SET_HANDLER(TL0850);
    PARENT_CALL(0);
    apic_write(APIC_ICR_LOW, SELF_NMI);
    WAIT(state->nmis == 1);
    PARENT_CALL(0);
    CHECK_EQ(SHARED[0], 3);
    /* The parent masks the next NMI until it clears the bit again. */
    state->handler = 0;
    PARENT_CALL(2);
    apic_write(APIC_ICR_LOW, SELF_NMI);
    delay(QUIET);
    CHECK_EQ(state->nmis, 1);
    PARENT_CALL(3);
    WAIT(state->nmis == 2);
}

TLFS_PROGRAM_TEST(TL0850, .lapic = true, .call = call)

REGISTER_TLFS_TEST(TL0850, test,
                   "NMI mask is reported inside the handler and can be set by the parent",
                   TLFS_SPEC_V6_0B, "7.9");
