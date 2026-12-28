/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.11 maps the control fields of the enlightened VMCS. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1262)
{
    NESTED_CALL(rdtsc());
}

TLFS_GUEST(TL1262)
{
    SETUP_NESTED(TL1262);
    const uint64_t offset = UINT64_C(1) << 58;
    vmcs->processor_controls = vmx_control(state, MSR_VMX_PROC, PROC_TSC_OFFSET | PROC_MSR_BITMAPS);
    vmcs->tsc_offset = offset;
    uint64_t before = rdtsc();
    EXPECT_EXIT(vmcs, EXIT_VMCALL);
    CHECK_GE(state->nested[NESTED_RAX], before + offset);
    CHECK_LE(state->nested[NESTED_RAX], rdtsc() + offset);
}

TLFS_PROGRAM_TEST(TL1262, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1262, test,
                   "TSC offset shifts the TSC of the nested guest",
                   TLFS_SPEC_V6_0B, "16.11");
