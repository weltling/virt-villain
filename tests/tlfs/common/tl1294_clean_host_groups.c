/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.5 lets the hypervisor cache the fields whose clean bit is set. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1294)
{
    for (unsigned i = 0; i < 10; ++i)
        NESTED_CALL(i);
}

TLFS_GUEST(TL1294)
{
    SETUP_NESTED(TL1294);
    enum { MSR_FS_BASE = 0xc0000100 };
    /* VM entries of this library always clear both host groups. */
    state->clean = CLEAN_ALL;
    for (unsigned i = 0; i < 10; ++i) {
        vmcs->host_fs_base = PAGE(i);
        vmcs->host_sysenter_esp = PAGE(10 + i);
        EXPECT_CALL(vmcs, i);
        CHECK_EQ(rdmsr(MSR_FS_BASE), PAGE(i));
        CHECK_EQ(rdmsr(0x175), PAGE(10 + i));
    }
}

TLFS_PROGRAM_TEST(TL1294, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1294, test,
                   "Cleared HOST_POINTER and HOST_GRP1 bits reload the groups",
                   TLFS_SPEC_V6_0B, "16.5");
