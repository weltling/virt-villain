/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b appendix C lists the MSRs that return the frequencies of the TSC and of the APIC
 * timer.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0523)
{
    if (vp == 0) {
        SHARED[0] = rdmsr(MSR_TSC_FREQUENCY);
        SHARED[1] = rdmsr(MSR_APIC_FREQUENCY);
    }
    SYNC();
    CHECK_EQ(rdmsr(MSR_TSC_FREQUENCY), SHARED[0]);
    CHECK_EQ(rdmsr(MSR_APIC_FREQUENCY), SHARED[1]);
    CHECK_NE(SHARED[0], 0);
    CHECK_NE(SHARED[1], 0);
}

TLFS_PROGRAM_TEST(TL0523, .vps = 2, .privileges = TLFS_ACCESS_FREQUENCY,
                  .features = TLFS_FEATURE_FREQUENCY)

REGISTER_TLFS_TEST(TL0523, test,
                   "Frequency MSRs return the same values on both VPs",
                   TLFS_SPEC_V6_0B, "App. C");
