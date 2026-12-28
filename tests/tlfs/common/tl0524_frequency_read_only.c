/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b appendix C lists the frequency MSRs as read only. */
#include "tlfs/program.h"

TLFS_GUEST(TL0524)
{
    uint64_t tsc = rdmsr(MSR_TSC_FREQUENCY);
    CHECK_GP(try_wrmsr(state, MSR_TSC_FREQUENCY, tsc));
    CHECK_GP(try_wrmsr(state, MSR_APIC_FREQUENCY, rdmsr(MSR_APIC_FREQUENCY)));
    CHECK_EQ(rdmsr(MSR_TSC_FREQUENCY), tsc);
}

TLFS_PROGRAM_TEST(TL0524, .privileges = TLFS_ACCESS_FREQUENCY, .features = TLFS_FEATURE_FREQUENCY)

REGISTER_TLFS_TEST(TL0524, test,
                   "Frequency MSRs reject writes",
                   TLFS_SPEC_V6_0B, "App. C");
