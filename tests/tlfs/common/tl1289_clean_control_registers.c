/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.5 lets the hypervisor cache the fields whose clean bit is set. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1289)
{
    NESTED_CALL(read_cr4() & 4);
    NESTED_CALL(read_cr4() & 4);
}

TLFS_GUEST(TL1289)
{
    SETUP_NESTED(TL1289);
    enum { CR4_TSD = 1 << 2 };
    EXPECT_CALL(vmcs, 0);
    /* The bit of the changed group must be clear, all others can stay set. */
    state->clean = CLEAN_ALL & ~CLEAN_CRDR;
    vmcs->cr4_mask = CR4_TSD;
    vmcs->cr4_shadow = CR4_TSD;
    EXPECT_CALL(vmcs, CR4_TSD);
}

TLFS_PROGRAM_TEST(TL1289, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1289, test,
                   "Cleared CRDR bit reloads the group",
                   TLFS_SPEC_V6_0B, "16.5");
