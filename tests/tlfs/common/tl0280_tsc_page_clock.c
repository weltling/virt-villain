/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.7 defines both clock sources as the reference time of the partition. */
#include "tlfs/program.h"

TLFS_GUEST(TL0280)
{
    if (vp == 0)
        wrmsr(MSR_TSC_PAGE, PAGE(0) | ENABLE);
    if (!reference_time(PAGE(0)))
        UNSUPPORTED();
    for (unsigned i = 0; i < 10000; ++i) {
        uint64_t before = rdmsr(MSR_CLOCK), now = reference_time(PAGE(0));
        uint64_t after = rdmsr(MSR_CLOCK);
        /* Both sources round down, so allow a difference of one unit. */
        CHECK_GE(now + 1, before);
        CHECK_LE(now, after + 1);
    }
}

TLFS_PROGRAM_TEST(TL0280, .privileges = TLFS_ACCESS_CLOCK | TLFS_ACCESS_TSC_PAGE)

REGISTER_TLFS_TEST(TL0280, test, "Time from the reference TSC page lies between two counter reads",
                   TLFS_SPEC_V6_0B, "12.7");
