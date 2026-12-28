/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.5 lets the hypervisor cache the fields whose clean bit is set. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1284)
{
    NESTED_CALL(1);
    NESTED_CALL(2);
}

TLFS_GUEST(TL1284)
{
    SETUP_NESTED(TL1284);
    apic_enable();
    EXPECT_CALL(vmcs, 1);
    self_ipi(VECTOR_A);
    /* The bit of the changed group must be clear, all others can stay set. */
    state->clean = CLEAN_ALL & ~CLEAN_CONTROL_GRP1;
    vmcs->pin_controls = vmx_control(state, MSR_VMX_PIN, PIN_EXTERNAL_INTERRUPT);
    EXPECT_EXIT(vmcs, EXIT_EXTERNAL_INTERRUPT);
    EXPECT_INTERRUPTS(1);
    EXPECT_CALL(vmcs, 2);
}

TLFS_PROGRAM_TEST(TL1284, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1284, test,
                   "Cleared CONTROL_GRP1 bit reloads the group",
                   TLFS_SPEC_V6_0B, "16.5");
