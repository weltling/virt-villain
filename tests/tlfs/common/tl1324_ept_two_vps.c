/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.9 supports second level translation that is compatible with EPT. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1324)
{
    for (unsigned i = 0; i < 200; ++i)
        NESTED_CALL(load(PAGE(8)));
}

TLFS_GUEST(TL1324)
{
    SETUP_NESTED(TL1324);
    if (vp == 0)
        build_ept(0);
    SYNC();
    vmcs->processor_controls = vmx_control(state, MSR_VMX_PROC, PROC_SECONDARY | PROC_MSR_BITMAPS);
    vmcs->secondary_controls = vmx_control(state, MSR_VMX_SECONDARY, SECONDARY_EPT);
    vmcs->ept_root = PAGE(0) | EPT_WRITE_BACK;
    for (uint64_t i = 0; i < 200; ++i) {
        if (vp == (i & 1)) {
            store(PAGE(9 + (i & 1)), MARK(i));
            store(ept_entry(0, PAGE(8)), PAGE(9 + (i & 1)) | EPT_ALL);
        }
        SYNC();
        invept(PAGE(0) | EPT_WRITE_BACK);
        EXPECT_CALL(vmcs, MARK(i));
        SYNC();
    }
}

TLFS_PROGRAM_TEST(TL1324, .nested = true, .privileges = TLFS_ACCESS_APIC, .vps = 2)

REGISTER_TLFS_TEST(TL1324, test,
                   "Second level mapping changed by one VP is visible on both after INVEPT",
                   TLFS_SPEC_V6_0B, "16.9");
