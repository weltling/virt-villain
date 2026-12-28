/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 12.7 defines the reference TSC page and how a guest computes the time from
 * it.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0519)
{
    wrmsr(MSR_TSC_PAGE, PAGE(0) | ENABLE);
    if (!reference_time(PAGE(0)))
        UNSUPPORTED();
    synic_enable(PAGE(1));
    wrmsr(MSR_SINT(1), VECTOR_A);
    for (uint32_t i = 1; i <= 50; ++i) {
        timer_start(0, 1, 2 * MS);
        while (state->interrupts < i)
            halt();
        uint64_t before = rdmsr(MSR_CLOCK), now = reference_time(PAGE(0));
        uint64_t after = rdmsr(MSR_CLOCK);
        /* Both sources round down, so allow a difference of one unit. */
        CHECK_GE(now + 1, before);
        CHECK_LE(now, after + 1);
        store32(SLOT(PAGE(1), 1), 0);
        wrmsr(MSR_EOM, 0);
    }
}

TLFS_PROGRAM_TEST(TL0519, .privileges = SYNIC_TIMERS | TLFS_ACCESS_TSC_PAGE)

REGISTER_TLFS_TEST(TL0519, test,
                   "Reference TSC page and counter agree right after a VP wakes",
                   TLFS_SPEC_V6_0B, "12.7");
