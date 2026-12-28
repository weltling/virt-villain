/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.5 lets the hypervisor cache the fields whose clean bit is set. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1297)
{
    for (unsigned i = 0; i < 500; ++i)
        NESTED_CALL(i);
}

TLFS_GUEST(TL1297)
{
    SETUP_NESTED(TL1297);
    /* Only RIP changes, which has no clean bit. */
    EXPECT_CALL(vmcs, 0);
    state->clean = CLEAN_ALL;
    for (unsigned i = 1; i < 500; ++i)
        EXPECT_CALL(vmcs, i);
    EXPECT_CALL(vmcs, NESTED_DONE);
}

TLFS_PROGRAM_TEST(TL1297, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1297, test,
                   "Nested guest continues with all other clean bits set",
                   TLFS_SPEC_V6_0B, "16.5");
