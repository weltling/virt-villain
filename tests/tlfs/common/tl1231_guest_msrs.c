/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.11 maps the guest state fields of the enlightened VMCS. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1231)
{
    NESTED_CALL(rdmsr(MSR_PAT));
    NESTED_CALL(rdmsr(MSR_EFER));
    NESTED_CALL(rdmsr(0x174));
    NESTED_CALL(rdmsr(0x175));
    NESTED_CALL(rdmsr(0x176));
}

TLFS_GUEST(TL1231)
{
    SETUP_NESTED(TL1231);
    const uint64_t pat = UINT64_C(0x0007010600070106);
    uint64_t efer = vmcs->guest_efer;
    vmcs->guest_pat = pat;
    vmcs->guest_sysenter_cs = 0x10;
    vmcs->guest_sysenter_esp = PAGE(5);
    vmcs->guest_sysenter_eip = PAGE(6);
    wrmsr(0x174, 0);
    EXPECT_CALL(vmcs, pat);
    EXPECT_CALL(vmcs, efer);
    EXPECT_CALL(vmcs, 0x10);
    EXPECT_CALL(vmcs, PAGE(5));
    EXPECT_CALL(vmcs, PAGE(6));
}

TLFS_PROGRAM_TEST(TL1231, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1231, test,
                   "Guest PAT, EFER and SYSENTER fields reach the nested guest",
                   TLFS_SPEC_V6_0B, "16.11");
