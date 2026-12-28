/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 8.7 virtualizes the TSC, which continues while the VP does not run. */
#include "tlfs/program.h"

TLFS_GUEST(TL0530)
{
    uint64_t tsc = rdtsc(), start = rdmsr(MSR_CLOCK);
    WAIT_CLOCK(start + 50 * MS);
    uint64_t cycles = rdtsc() - tsc, time = rdmsr(MSR_CLOCK) - start;
    uint64_t rate = cycles * 10000 / time;
    SETUP_SINT1();
    tsc = rdtsc();
    start = rdmsr(MSR_CLOCK);
    timer_start(0, 1, 200 * MS);
    while (!state->interrupts)
        halt();
    cycles = rdtsc() - tsc;
    time = rdmsr(MSR_CLOCK) - start;
    /* Allow one percent for the time between the reads. */
    CHECK_GE(cycles * 10000 / time, rate - rate / 100);
    CHECK_LE(cycles * 10000 / time, rate + rate / 100);
}

TLFS_PROGRAM_TEST(TL0530, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0530, test,
                   "TSC continues while the VP is halted",
                   TLFS_SPEC_V6_0B, "8.7");
