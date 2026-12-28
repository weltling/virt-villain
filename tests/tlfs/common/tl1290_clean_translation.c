/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.5 lets the hypervisor cache the fields whose clean bit is set. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1290)
{
    NESTED_CALL(load(PAGE(8)));
    NESTED_CALL(load(PAGE(8)));
}

TLFS_GUEST(TL1290)
{
    SETUP_NESTED(TL1290);
    /* Second level tables that map the first 2 MiB and the APIC one to one. */
    build_ept(0);
    vmcs->processor_controls = vmx_control(state, MSR_VMX_PROC, PROC_SECONDARY | PROC_MSR_BITMAPS);
    vmcs->secondary_controls = vmx_control(state, MSR_VMX_SECONDARY, SECONDARY_EPT);
    vmcs->ept_root = PAGE(0) | EPT_WRITE_BACK;
    build_ept(4);
    store(PAGE(8), MARK(8));
    store(PAGE(9), MARK(9));
    store(ept_entry(4, PAGE(8)), PAGE(9) | EPT_ALL);
    EXPECT_CALL(vmcs, MARK(8));
    /* The bit of the changed group must be clear, all others can stay set. */
    state->clean = CLEAN_ALL & ~CLEAN_CONTROL_XLAT;
    vmcs->ept_root = PAGE(4) | EPT_WRITE_BACK;
    EXPECT_CALL(vmcs, MARK(9));
}

TLFS_PROGRAM_TEST(TL1290, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1290, test,
                   "Cleared CONTROL_XLAT bit reloads the group",
                   TLFS_SPEC_V6_0B, "16.5");
