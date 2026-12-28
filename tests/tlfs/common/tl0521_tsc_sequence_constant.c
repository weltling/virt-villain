/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 12.7 defines the reference TSC page and how a guest computes the time from
 * it.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0521)
{
    wrmsr(MSR_TSC_PAGE, PAGE(0) | ENABLE);
    if (!reference_time(PAGE(0)))
        UNSUPPORTED();
    uint32_t sequence = load32(PAGE(0));
    uint64_t start = rdmsr(MSR_CLOCK);
    while (rdmsr(MSR_CLOCK) - start < 500 * MS)
        CHECK_EQ(load32(PAGE(0)), sequence);
}

TLFS_PROGRAM_TEST(TL0521, .privileges = TLFS_ACCESS_CLOCK | TLFS_ACCESS_TSC_PAGE)

REGISTER_TLFS_TEST(TL0521, test,
                   "Reference TSC sequence stays constant without migration",
                   TLFS_SPEC_V6_0B, "12.7");
