/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.11 maps the control fields of the enlightened VMCS. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1252)
{
    NESTED_CALL(1);
    __asm__ volatile ("hlt");
    NESTED_CALL(2);
}

TLFS_GUEST(TL1252)
{
    SETUP_NESTED(TL1252);
    apic_enable();
    vmcs->pin_controls = vmx_control(state, MSR_VMX_PIN, PIN_EXTERNAL_INTERRUPT);
    vmcs->processor_controls = vmx_control(state, MSR_VMX_PROC, PROC_HLT | PROC_MSR_BITMAPS);
    self_ipi(VECTOR_A);
    /* The interrupt leaves the nested guest although its interrupts are disabled. */
    EXPECT_EXIT(vmcs, EXIT_EXTERNAL_INTERRUPT);
    EXPECT_INTERRUPTS(1);
    EXPECT_CALL(vmcs, 1);
    EXPECT_EXIT(vmcs, EXIT_HLT);
    CHECK_EQ(vmcs->exit_length, 1);
    SKIP_INSTRUCTION(vmcs);
    EXPECT_CALL(vmcs, 2);
}

TLFS_PROGRAM_TEST(TL1252, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1252, test,
                   "Pin and processor controls enable the interrupt and HLT exits",
                   TLFS_SPEC_V6_0B, "16.11");
