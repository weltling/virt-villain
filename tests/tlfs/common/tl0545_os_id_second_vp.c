/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 2.6 makes the guest OS ID a register of the partition. */
#include "tlfs/program.h"

TLFS_GUEST(TL0545)
{
    for (uint64_t i = 1; i < 100; ++i) {
        if (vp == (i & 1))
            wrmsr(MSR_GUEST_OS_ID, MARK(i));
        SYNC();
        CHECK_EQ(rdmsr(MSR_GUEST_OS_ID), MARK(i));
        SYNC();
    }
}

TLFS_PROGRAM_TEST(TL0545, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0545, test,
                   "Guest OS ID write is visible on the other VP",
                   TLFS_SPEC_V6_0B, "2.6");
