/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.13 describes the calls that flush second level translations. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1327)
{
    NESTED_CALL(1);
}

TLFS_GUEST(TL1327)
{
    SETUP_NESTED(TL1327);
    enum { CALL_FLUSH_GPA_SPACE = 0x00af, CALL_FLUSH_GPA_LIST = 0x00b0, GPA_FLUSH = 1 << 18 };
    uint32_t regs[4];
    cpuid(0x4000000a, regs);
    if (!(regs[0] & GPA_FLUSH))
        UNSUPPORTED();
    ENABLE_HYPERCALLS();
    /* Second level tables that map the first 2 MiB and the APIC one to one. */
    build_ept(0);
    vmcs->processor_controls = vmx_control(state, MSR_VMX_PROC, PROC_SECONDARY | PROC_MSR_BITMAPS);
    vmcs->secondary_controls = vmx_control(state, MSR_VMX_SECONDARY, SECONDARY_EPT);
    vmcs->ept_root = PAGE(0) | EPT_WRITE_BACK;
    EXPECT_CALL(vmcs, 1);
    store(INPUT(vp), vmcs->ept_root);
    store(INPUT(vp) + 8, 0);
    store(INPUT(vp) + 8, 1);
    store(INPUT(vp) + 16, PAGE(8));
    CHECK_EQ(STATUS(hypercall(CALL_FLUSH_GPA_SPACE, INPUT(vp), 0)), INVALID_PARAMETER);
    CHECK_EQ(STATUS(hypercall(CALL_FLUSH_GPA_LIST | CALL_REPS(1), INPUT(vp), 0)),
             INVALID_PARAMETER);
}

TLFS_PROGRAM_TEST(TL1327, .nested = true, .privileges = TLFS_ACCESS_APIC | TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL1327, test,
                   "GPA flush calls reject reserved flags",
                   TLFS_SPEC_V6_0B, "16.13");
