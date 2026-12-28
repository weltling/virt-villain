/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.5 defines version 1 as the only version. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1183)
{
    NESTED_CALL(1);
}

TLFS_GUEST(TL1183)
{
    SETUP_NESTED(TL1183);
    vmcs->version = 5;
    CHECK_NE(try_enter(state, vmcs), 0);
    vmcs->version = 1;
    EXPECT_CALL(vmcs, 1);
}

TLFS_PROGRAM_TEST(TL1183, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1183, test,
                   "Unsupported version fails the VM entry",
                   TLFS_SPEC_V6_0B, "16.5");
