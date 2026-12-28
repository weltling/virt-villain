/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 16.6 defines the reenlightenment controls, which take effect after a
 * migration.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0584)
{
    CHECK_EQ(rdmsr(MSR_TSC_EMULATION), 0);
    wrmsr(MSR_TSC_EMULATION, ENABLE);
    CHECK_EQ(rdmsr(MSR_TSC_EMULATION), ENABLE);
    wrmsr(MSR_TSC_EMULATION, 0);
    CHECK_EQ(rdmsr(MSR_TSC_EMULATION), 0);
}

TLFS_PROGRAM_TEST(TL0584, .privileges = TLFS_ACCESS_REENLIGHTENMENT)

REGISTER_TLFS_TEST(TL0584, test,
                   "TSC emulation control can be cleared again",
                   TLFS_SPEC_V6_0B, "16.6");
