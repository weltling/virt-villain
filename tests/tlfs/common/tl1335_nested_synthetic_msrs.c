/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.10 describes the access of a nested guest to synthetic MSRs. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1335)
{
    uint64_t value;
    try_rdmsr(state, MSR_GUEST_OS_ID, &value);
    try_wrmsr(state, MSR_HYPERCALL, TLFS_HYPERCALL_PAGE | ENABLE);
    NESTED_CALL(1);
}

TLFS_GUEST(TL1335)
{
    SETUP_NESTED(TL1335);
    /* The bitmaps do not cover these MSRs, so the nested hypervisor sees every access. */
    wrmsr(MSR_GUEST_OS_ID, OS_ID);
    EXPECT_EXIT(vmcs, EXIT_MSR_READ);
    CHECK_EQ(state->nested[NESTED_RCX], MSR_GUEST_OS_ID);
    SKIP_INSTRUCTION(vmcs);
    EXPECT_EXIT(vmcs, EXIT_MSR_WRITE);
    CHECK_EQ(state->nested[NESTED_RCX], MSR_HYPERCALL);
    SKIP_INSTRUCTION(vmcs);
    EXPECT_CALL(vmcs, 1);
    CHECK_EQ(rdmsr(MSR_HYPERCALL), 0);
}

TLFS_PROGRAM_TEST(TL1335, .nested = true, .privileges = TLFS_ACCESS_APIC | TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL1335, test,
                   "Nested guest cannot reach the synthetic MSRs of its hypervisor",
                   TLFS_SPEC_V6_0B, "16.10");
