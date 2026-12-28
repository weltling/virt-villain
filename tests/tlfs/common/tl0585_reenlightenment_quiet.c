/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 16.6 defines the reenlightenment controls, which take effect after a
 * migration.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0585)
{
    apic_enable();
    wrmsr(MSR_REENLIGHTENMENT, UINT64_C(1) << 16 | VECTOR_A);
    wrmsr(MSR_TSC_EMULATION, ENABLE);
    EXPECT_QUIET();
    CHECK_EQ(rdmsr(MSR_TSC_EMULATION_STATUS), 0);
}

TLFS_PROGRAM_TEST(TL0585, .privileges = TLFS_ACCESS_REENLIGHTENMENT)

REGISTER_TLFS_TEST(TL0585, test,
                   "Reenlightenment raises no interrupt without a migration",
                   TLFS_SPEC_V6_0B, "16.6");
