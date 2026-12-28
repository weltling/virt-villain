/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 16.6 defines the reenlightenment controls, which take effect after a
 * migration.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0583)
{
    const uint64_t control = UINT64_C(1) << 32 | UINT64_C(1) << 16 | VECTOR_A;
    if (vp == 0)
        wrmsr(MSR_REENLIGHTENMENT, control);
    SYNC();
    CHECK_EQ(rdmsr(MSR_REENLIGHTENMENT), control);
}

TLFS_PROGRAM_TEST(TL0583, .vps = 2, .privileges = TLFS_ACCESS_REENLIGHTENMENT)

REGISTER_TLFS_TEST(TL0583, test,
                   "Reenlightenment control keeps a target VP other than zero",
                   TLFS_SPEC_V6_0B, "16.6");
