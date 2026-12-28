/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 12.7 defines the reference TSC page and how a guest computes the time from
 * it.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0503)
{
    if (vp == 0) {
        wrmsr(MSR_TSC_PAGE, PAGE(0) | ENABLE);
        for (unsigned i = 0; i < 3; ++i)
            SHARED[i] = load(PAGE(0) + 8 * i);
    }
    SYNC();
    if (!load32(PAGE(0)))
        UNSUPPORTED();
    for (unsigned i = 0; i < 3; ++i)
        CHECK_EQ(load(PAGE(0) + 8 * i), SHARED[i]);
    SYNC();
}

TLFS_PROGRAM_TEST(TL0503, .vps = 2, .privileges = TLFS_ACCESS_CLOCK | TLFS_ACCESS_TSC_PAGE)

REGISTER_TLFS_TEST(TL0503, test,
                   "Reference TSC page contents are the same on both VPs",
                   TLFS_SPEC_V6_0B, "12.7");
