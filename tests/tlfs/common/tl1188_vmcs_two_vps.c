/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.5 describes how a nested hypervisor activates an enlightened VMCS. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1188)
{
    for (unsigned i = 0; i < 1000; ++i)
        NESTED_CALL(0x10000 * vp + i);
}

TLFS_GUEST(TL1188)
{
    SETUP_NESTED(TL1188);
    SYNC();
    for (unsigned i = 0; i < 1000; ++i)
        EXPECT_CALL(vmcs, 0x10000 * vp + i);
    SYNC();
}

TLFS_PROGRAM_TEST(TL1188, .nested = true, .privileges = TLFS_ACCESS_APIC, .vps = 2)

REGISTER_TLFS_TEST(TL1188, test,
                   "Both VPs run their own enlightened VMCS",
                   TLFS_SPEC_V6_0B, "16.5");
