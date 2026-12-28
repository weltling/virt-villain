/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.5 describes how a nested hypervisor activates an enlightened VMCS. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1179)
{
    for (unsigned i = 0; i < 100; ++i)
        NESTED_CALL(i);
}

TLFS_GUEST(TL1179)
{
    SETUP_NESTED(TL1179);
    /* The first entry uses VMLAUNCH and all others use VMRESUME. */
    for (unsigned i = 0; i < 100; ++i)
        EXPECT_CALL(vmcs, i);
    EXPECT_CALL(vmcs, NESTED_DONE);
    CHECK_EQ(vmcs->exit_length, 3);
}

TLFS_PROGRAM_TEST(TL1179, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1179, test,
                   "Nested guest runs with an enlightened VMCS",
                   TLFS_SPEC_V6_0B, "16.5");
