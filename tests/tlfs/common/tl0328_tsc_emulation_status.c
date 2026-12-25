/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.6 emulates TSC accesses only after a migration. */
#include "tlfs/program.h"

TLFS_GUEST(TL0328)
{
    CHECK_EQ(rdmsr(MSR_TSC_EMULATION_STATUS) & ENABLE, 0);
    wrmsr(MSR_TSC_EMULATION, ENABLE);
    CHECK_EQ(rdmsr(MSR_TSC_EMULATION) & ENABLE, ENABLE);
    CHECK_EQ(rdmsr(MSR_TSC_EMULATION_STATUS) & ENABLE, 0);
}

TLFS_PROGRAM_TEST(TL0328, .privileges = TLFS_ACCESS_REENLIGHTENMENT)

REGISTER_TLFS_TEST(TL0328, test, "TSC emulation status shows no emulation before a migration",
                   TLFS_SPEC_V6_0B, "16.6");
