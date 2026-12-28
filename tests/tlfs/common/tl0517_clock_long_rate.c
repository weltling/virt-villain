/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 12.1 defines a partition wide reference counter with a constant rate of 100
 * ns units.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0517)
{
    uint64_t tsc = rdtsc(), start = rdmsr(MSR_CLOCK);
    WAIT_CLOCK(start + 100 * MS);
    uint64_t rate = rdtsc() - tsc, time = rdmsr(MSR_CLOCK) - start;
    rate = rate * 10000 / time;
    WAIT_CLOCK(start + 1000 * MS);
    uint64_t cycles = rdtsc() - tsc;
    time = rdmsr(MSR_CLOCK) - start;
    /* Allow one percent for the time between the reads. */
    CHECK_GE(cycles * 10000 / time, rate - rate / 100);
    CHECK_LE(cycles * 10000 / time, rate + rate / 100);
}

TLFS_PROGRAM_TEST(TL0517, .privileges = TLFS_ACCESS_CLOCK)

REGISTER_TLFS_TEST(TL0517, test,
                   "Reference counter keeps its rate across one second",
                   TLFS_SPEC_V6_0B, "12.1");
