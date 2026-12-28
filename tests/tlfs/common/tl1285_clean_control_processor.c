/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.5 lets the hypervisor cache the fields whose clean bit is set. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1285)
{
    NESTED_CALL(1);
    __asm__ volatile ("hlt");
}

TLFS_GUEST(TL1285)
{
    SETUP_NESTED(TL1285);
    EXPECT_CALL(vmcs, 1);
    /* The bit of the changed group must be clear, all others can stay set. */
    state->clean = CLEAN_ALL & ~CLEAN_CONTROL_PROC;
    vmcs->processor_controls = vmx_control(state, MSR_VMX_PROC, PROC_HLT | PROC_MSR_BITMAPS);
    EXPECT_EXIT(vmcs, EXIT_HLT);
}

TLFS_PROGRAM_TEST(TL1285, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1285, test,
                   "Cleared CONTROL_PROC bit reloads the group",
                   TLFS_SPEC_V6_0B, "16.5");
