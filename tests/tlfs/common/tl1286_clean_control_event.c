/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.5 lets the hypervisor cache the fields whose clean bit is set. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1286)
{
    irq_on();
    NESTED_CALL(state->interrupts);
    NESTED_CALL(state->interrupts);
}

TLFS_GUEST(TL1286)
{
    SETUP_NESTED(TL1286);
    apic_enable();
    EXPECT_CALL(vmcs, 0);
    /* The bit of the changed group must be clear, all others can stay set. */
    state->clean = CLEAN_ALL & ~CLEAN_CONTROL_EVENT;
    vmcs->entry_interruption = EVENT(EVENT_INTERRUPT, VECTOR_A);
    EXPECT_CALL(vmcs, 1);
}

TLFS_PROGRAM_TEST(TL1286, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1286, test,
                   "Cleared CONTROL_EVENT bit reloads the group",
                   TLFS_SPEC_V6_0B, "16.5");
