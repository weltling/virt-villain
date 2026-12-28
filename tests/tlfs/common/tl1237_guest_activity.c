/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.11 maps the guest state fields of the enlightened VMCS. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1237)
{
    NESTED_CALL(1);
}

TLFS_GUEST(TL1237)
{
    SETUP_NESTED(TL1237);
    enum { ACTIVITY_HLT = 1, MSR_VMX_MISC = 0x485, HLT_SUPPORTED = 1 << 6 };
    if (!(rdmsr(MSR_VMX_MISC) & HLT_SUPPORTED))
        UNSUPPORTED();
    apic_enable();
    /* The nested guest sleeps until the interrupt leaves it with an exit. */
    vmcs->pin_controls = vmx_control(state, MSR_VMX_PIN, PIN_EXTERNAL_INTERRUPT);
    vmcs->guest_activity = ACTIVITY_HLT;
    self_ipi(VECTOR_A);
    EXPECT_EXIT(vmcs, EXIT_EXTERNAL_INTERRUPT);
    EXPECT_INTERRUPTS(1);
    vmcs->guest_activity = 0;
    EXPECT_CALL(vmcs, 1);
}

TLFS_PROGRAM_TEST(TL1237, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1237, test,
                   "Guest activity state field halts the nested guest",
                   TLFS_SPEC_V6_0B, "16.11");
