/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.9 supports second level translation that is compatible with EPT. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1322)
{
    NESTED_CALL(load(UINT64_C(0x800000) + PAGE(8)));
}

TLFS_GUEST(TL1322)
{
    SETUP_NESTED(TL1322);
    /* Second level tables that map the first 2 MiB and the APIC one to one. */
    build_ept(0);
    vmcs->processor_controls = vmx_control(state, MSR_VMX_PROC, PROC_SECONDARY | PROC_MSR_BITMAPS);
    vmcs->secondary_controls = vmx_control(state, MSR_VMX_SECONDARY, SECONDARY_EPT);
    vmcs->ept_root = PAGE(0) | EPT_WRITE_BACK;
    store(PAGE(8), MARK(8));
    /* The guest and the second level both map 2 MiB at 8 MiB to the first guest RAM. */
    store(TLFS_STATE_BASE + 2 * TLFS_STATE_PAGE + 8 * 4, UINT64_C(0x800000) | PTE_LARGE | PTE_RW);
    store(PAGE(2) + 8 * 4, EPT_ALL | PTE_LARGE);
    EXPECT_CALL(vmcs, MARK(8));
}

TLFS_PROGRAM_TEST(TL1322, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1322, test,
                   "EPT large page works",
                   TLFS_SPEC_V6_0B, "16.9");
