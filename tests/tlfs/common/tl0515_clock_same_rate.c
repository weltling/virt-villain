/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 12.1 defines a partition wide reference counter with a constant rate of 100
 * ns units.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0515)
{
    SYNC();
    uint64_t tsc = rdtsc(), start = rdmsr(MSR_CLOCK);
    WAIT_CLOCK(start + 100 * MS);
    uint64_t cycles = rdtsc() - tsc, time = rdmsr(MSR_CLOCK) - start;
    SHARED[vp] = cycles * 10000 / time;
    SYNC();
    /* Allow one percent for the time between the reads. */
    CHECK_GE(SHARED[0], SHARED[1] - SHARED[1] / 100);
    CHECK_LE(SHARED[0], SHARED[1] + SHARED[1] / 100);
}

TLFS_PROGRAM_TEST(TL0515, .vps = 2, .privileges = TLFS_ACCESS_CLOCK)

REGISTER_TLFS_TEST(TL0515, test,
                   "Reference counter advances at the same rate on both VPs",
                   TLFS_SPEC_V6_0B, "12.1");
