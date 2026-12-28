/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 12.7 defines the reference TSC page and how a guest computes the time from
 * it.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0504)
{
    wrmsr(MSR_TSC_PAGE, PAGE(0) | ENABLE);
    if (!reference_time(PAGE(0)))
        UNSUPPORTED();
    for (unsigned i = 0; i < 100; ++i) {
        wrmsr(MSR_TSC_PAGE, 0);
        wrmsr(MSR_TSC_PAGE, PAGE(i & 1) | ENABLE);
        uint64_t before = rdmsr(MSR_CLOCK), now = reference_time(PAGE(i & 1));
        uint64_t after = rdmsr(MSR_CLOCK);
        /* Both sources round down, so allow a difference of one unit. */
        CHECK_GE(now + 1, before);
        CHECK_LE(now, after + 1);
    }
}

TLFS_PROGRAM_TEST(TL0504, .privileges = TLFS_ACCESS_CLOCK | TLFS_ACCESS_TSC_PAGE)

REGISTER_TLFS_TEST(TL0504, test,
                   "Reference TSC page disabled and enabled again is valid",
                   TLFS_SPEC_V6_0B, "12.7");
