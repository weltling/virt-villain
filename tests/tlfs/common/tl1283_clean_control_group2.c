/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.5 lets the hypervisor cache the fields whose clean bit is set. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1283)
{
    NESTED_CALL(1);
    NESTED_CALL(rdtsc());
}

TLFS_GUEST(TL1283)
{
    SETUP_NESTED(TL1283);
    vmcs->processor_controls = vmx_control(state, MSR_VMX_PROC, PROC_TSC_OFFSET | PROC_MSR_BITMAPS);
    EXPECT_CALL(vmcs, 1);
    /* The bit of the changed group must be clear, all others can stay set. */
    state->clean = CLEAN_ALL & ~CLEAN_CONTROL_GRP2;
    vmcs->tsc_offset = UINT64_C(1) << 58;
    EXPECT_EXIT(vmcs, EXIT_VMCALL);
    CHECK_GE(state->nested[NESTED_RAX], UINT64_C(1) << 58);
}

TLFS_PROGRAM_TEST(TL1283, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1283, test,
                   "Cleared CONTROL_GRP2 bit reloads the group",
                   TLFS_SPEC_V6_0B, "16.5");
