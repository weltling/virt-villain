/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.5 describes how a nested hypervisor activates an enlightened VMCS. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1184)
{
    NESTED_CALL(1);
}

TLFS_GUEST(TL1184)
{
    SETUP_NESTED(TL1184);
    /* Without the field in the assist page there is no current VMCS. */
    store(NESTED_ASSIST(vp) + 40, 0);
    CHECK_NE(try_enter(state, vmcs), 0);
    store(NESTED_ASSIST(vp) + 40, 1);
    EXPECT_CALL(vmcs, 1);
}

TLFS_PROGRAM_TEST(TL1184, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1184, test,
                   "VM entry fails while the assist page does not enable enlightened entries",
                   TLFS_SPEC_V6_0B, "16.5");
