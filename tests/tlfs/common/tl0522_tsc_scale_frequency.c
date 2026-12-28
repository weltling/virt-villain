/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 12.7 defines the reference TSC page and how a guest computes the time from
 * it.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0522)
{
    wrmsr(MSR_TSC_PAGE, PAGE(0) | ENABLE);
    if (!reference_time(PAGE(0)))
        UNSUPPORTED();
    /* The scale turns the cycles of one second into the units of one second. */
    uint64_t units, cycles = rdmsr(MSR_TSC_FREQUENCY);
    __asm__ ("mulq %2" : "=d"(units), "+a"(cycles) : "r"(load(PAGE(0) + 8)) : "cc");
    CHECK_GE(units, 1000 * MS - MS / 10);
    CHECK_LE(units, 1000 * MS + MS / 10);
}

TLFS_PROGRAM_TEST(TL0522,
                  .privileges = TLFS_ACCESS_CLOCK | TLFS_ACCESS_TSC_PAGE | TLFS_ACCESS_FREQUENCY,
                  .features = TLFS_FEATURE_FREQUENCY)

REGISTER_TLFS_TEST(TL0522, test,
                   "Reference TSC scale matches the TSC frequency MSR",
                   TLFS_SPEC_V6_0B, "12.7");
