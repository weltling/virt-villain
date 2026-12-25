/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 2.6 disables the hypercall page of the partition when the guest OS ID becomes
 * zero.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0173)
{
    if (vp == 0)
        ENABLE_HYPERCALLS();
    SYNC();
    CHECK_EQ(rdmsr(MSR_HYPERCALL) & ENABLE, ENABLE);
    SYNC();
    if (vp == 1)
        wrmsr(MSR_GUEST_OS_ID, 0);
    SYNC();
    CHECK_EQ(rdmsr(MSR_HYPERCALL) & ENABLE, 0);
}

TLFS_PROGRAM_TEST(TL0173, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0173, test,
                   "Clearing the guest OS ID on VP1 disables the hypercall page for both VPs",
                   TLFS_SPEC_V6_0B, "2.6");
