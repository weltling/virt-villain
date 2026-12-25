/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 12.1 keeps the reference counter running unless every VP is explicitly
 * suspended.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0279)
{
    SETUP_SINT1();
    uint64_t tsc = rdtsc(), start = rdmsr(MSR_CLOCK);
    delay(QUIET);
    uint64_t busy_tsc = rdtsc() - tsc, busy = rdmsr(MSR_CLOCK) - start;
    timer_start(0, 1, 100 * MS);
    tsc = rdtsc();
    start = rdmsr(MSR_CLOCK);
    while (!state->interrupts)
        halt();
    uint64_t halted_tsc = rdtsc() - tsc, halted = rdmsr(MSR_CLOCK) - start;
    /* The counter must keep its rate against the TSC within ten percent. */
    CHECK_GE(halted * (busy_tsc >> 10) * 10, busy * (halted_tsc >> 10) * 9);
}

TLFS_PROGRAM_TEST(TL0279, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0279, test, "Reference counter continues while the VP is halted",
                   TLFS_SPEC_V6_0B, "12.1");
