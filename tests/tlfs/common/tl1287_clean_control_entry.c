/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.5 lets the hypervisor cache the fields whose clean bit is set. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1287)
{
    NESTED_CALL(rdmsr(MSR_PAT));
    NESTED_CALL(rdmsr(MSR_PAT));
}

TLFS_GUEST(TL1287)
{
    SETUP_NESTED(TL1287);
    enum { ENTRY_LOAD_PAT = 1 << 14 };
    const uint64_t pat = UINT64_C(0x0007010600070106);
    uint32_t entry = vmcs->entry_controls;
    uint64_t before = vmcs->guest_pat;
    vmcs->entry_controls = entry & ~ENTRY_LOAD_PAT;
    vmcs->guest_pat = pat;
    /* The nested guest keeps the PAT of the VP until the control is set. */
    EXPECT_CALL(vmcs, before);
    vmcs->guest_pat = pat;
    /* The bit of the changed group must be clear, all others can stay set. */
    state->clean = CLEAN_ALL & ~(CLEAN_CONTROL_ENTRY | CLEAN_GUEST_GRP1);
    vmcs->entry_controls = entry;
    EXPECT_CALL(vmcs, pat);
}

TLFS_PROGRAM_TEST(TL1287, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1287, test,
                   "Cleared CONTROL_ENTRY bit reloads the group",
                   TLFS_SPEC_V6_0B, "16.5");
