/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.11 maps the VPID field of the enlightened VMCS. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1269)
{
    for (unsigned i = 0; i < 4; ++i)
        NESTED_CALL(load(WINDOW(0)));
}

TLFS_GUEST(TL1269)
{
    SETUP_NESTED(TL1269);
    store(PAGE(0), MARK(0));
    store(PAGE(1), MARK(1));
    vmcs->processor_controls = vmx_control(state, MSR_VMX_PROC, PROC_SECONDARY | PROC_MSR_BITMAPS);
    vmcs->secondary_controls = vmx_control(state, MSR_VMX_SECONDARY, SECONDARY_VPID);
    vmcs->vpid = 1;
    map(0, PAGE(0) | PTE_RW);
    EXPECT_CALL(vmcs, MARK(0));
    /* INVVPID for one context removes the old translation. */
    map(0, PAGE(1) | PTE_RW);
    invvpid(1);
    EXPECT_CALL(vmcs, MARK(1));
    /* Another VPID cannot use the translations of the first one. */
    map(0, PAGE(0) | PTE_RW);
    vmcs->vpid = 2;
    EXPECT_CALL(vmcs, MARK(0));
}

TLFS_PROGRAM_TEST(TL1269, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1269, test,
                   "VPID field separates translations and INVVPID removes them",
                   TLFS_SPEC_V6_0B, "16.11");
