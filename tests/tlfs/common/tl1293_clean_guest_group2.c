/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.5 lets the hypervisor cache the fields whose clean bit is set. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1293)
{
    NESTED_CALL(rdmsr(0xc0000100));
    NESTED_CALL(rdmsr(0xc0000100));
}

TLFS_GUEST(TL1293)
{
    SETUP_NESTED(TL1293);
    vmcs->guest_base[SEGMENT_FS] = PAGE(5);
    EXPECT_CALL(vmcs, PAGE(5));
    /* The bit of the changed group must be clear, all others can stay set. */
    state->clean = CLEAN_ALL & ~CLEAN_GUEST_GRP2;
    vmcs->guest_base[SEGMENT_FS] = PAGE(6);
    EXPECT_CALL(vmcs, PAGE(6));
}

TLFS_PROGRAM_TEST(TL1293, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1293, test,
                   "Cleared GUEST_GRP2 bit reloads the group",
                   TLFS_SPEC_V6_0B, "16.5");
