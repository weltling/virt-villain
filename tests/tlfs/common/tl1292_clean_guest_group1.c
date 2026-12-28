/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.5 lets the hypervisor cache the fields whose clean bit is set. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1292)
{
    NESTED_CALL(rdmsr(0x175));
    NESTED_CALL(rdmsr(0x175));
}

TLFS_GUEST(TL1292)
{
    SETUP_NESTED(TL1292);
    vmcs->guest_sysenter_esp = PAGE(5);
    EXPECT_CALL(vmcs, PAGE(5));
    /* The bit of the changed group must be clear, all others can stay set. */
    state->clean = CLEAN_ALL & ~CLEAN_GUEST_GRP1;
    vmcs->guest_sysenter_esp = PAGE(6);
    EXPECT_CALL(vmcs, PAGE(6));
}

TLFS_PROGRAM_TEST(TL1292, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1292, test,
                   "Cleared GUEST_GRP1 bit reloads the group",
                   TLFS_SPEC_V6_0B, "16.5");
