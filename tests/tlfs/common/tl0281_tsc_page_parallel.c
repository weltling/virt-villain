/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.7 keeps the reference time consistent between all VPs. */
#include "tlfs/program.h"

TLFS_GUEST(TL0281)
{
    if (vp == 0)
        wrmsr(MSR_TSC_PAGE, PAGE(0) | ENABLE);
    SYNC();
    if (!reference_time(PAGE(0)))
        UNSUPPORTED();
    SYNC();
    for (unsigned i = 0; i < 50000; ++i) {
        uint64_t other = SHARED[!vp], now = reference_time(PAGE(0));
        CHECK_GE(now, other);
        CHECK_GE(now, SHARED[vp]);
        SHARED[vp] = now;
    }
}

TLFS_PROGRAM_TEST(TL0281, .vps = 2, .privileges = TLFS_ACCESS_CLOCK | TLFS_ACCESS_TSC_PAGE)

REGISTER_TLFS_TEST(TL0281, test, "Time from the reference TSC page never goes backward across VPs",
                   TLFS_SPEC_V6_0B, "12.7");
