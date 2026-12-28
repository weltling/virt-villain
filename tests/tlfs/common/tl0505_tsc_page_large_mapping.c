/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 12.7 defines the reference TSC page and how a guest computes the time from
 * it.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0505)
{
    /* A 2 MiB page at 8 MiB maps the first guest RAM. */
    const uint64_t large = 0x800000;
    store(TLFS_STATE_BASE + 2 * TLFS_STATE_PAGE + 8 * (large >> 21), PTE_LARGE | PTE_RW);
    wrmsr(MSR_TSC_PAGE, PAGE(0) | ENABLE);
    if (!reference_time(PAGE(0)))
        UNSUPPORTED();
    uint64_t before = rdmsr(MSR_CLOCK), now = reference_time(large + PAGE(0));
    uint64_t after = rdmsr(MSR_CLOCK);
    /* Both sources round down, so allow a difference of one unit. */
    CHECK_GE(now + 1, before);
    CHECK_LE(now, after + 1);
    CHECK_EQ(load(large + PAGE(0) + 8), load(PAGE(0) + 8));
}

TLFS_PROGRAM_TEST(TL0505, .privileges = TLFS_ACCESS_CLOCK | TLFS_ACCESS_TSC_PAGE)

REGISTER_TLFS_TEST(TL0505, test,
                   "Reference TSC page works inside a 2 MiB mapping",
                   TLFS_SPEC_V6_0B, "12.7");
