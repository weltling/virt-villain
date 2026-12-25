/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b appendix C reports the frequency of the TSC in Hz. */
#include "tlfs/program.h"

TLFS_GUEST(TL0284)
{
    uint64_t tsc = rdtsc(), start = rdmsr(MSR_CLOCK);
    WAIT_CLOCK(start + 100 * MS);
    uint64_t cycles = rdtsc() - tsc, time = rdmsr(MSR_CLOCK) - start;
    uint64_t expected = rdmsr(MSR_TSC_FREQUENCY) / 1000 * time / 10000;
    /* Allow one percent for the time between the reads. */
    CHECK_GE(cycles, expected - expected / 100);
    CHECK_LE(cycles, expected + expected / 100);
}

TLFS_PROGRAM_TEST(TL0284, .privileges = TLFS_ACCESS_CLOCK | TLFS_ACCESS_FREQUENCY,
                  .features = TLFS_FEATURE_FREQUENCY)

REGISTER_TLFS_TEST(TL0284, test,
                   "TSC frequency MSR matches the TSC rate against the reference counter",
                   TLFS_SPEC_V6_0B, "App. C");
