/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.1 returns strictly increasing values on successive accesses by any VP. */
#include "tlfs/program.h"

TLFS_GUEST(TL0277)
{
    for (unsigned i = 0; i < 2000; ++i) {
        WAIT(SHARED[0] % 2 == vp);
        uint64_t now = rdmsr(MSR_CLOCK);
        CHECK_GT(now, SHARED[1]);
        SHARED[1] = now;
        ++SHARED[0];
    }
}

TLFS_PROGRAM_TEST(TL0277, .vps = 2, .privileges = TLFS_ACCESS_CLOCK)

REGISTER_TLFS_TEST(TL0277, test,
                   "Reference counter strictly increases across reads that alternate between VPs",
                   TLFS_SPEC_V6_0B, "12.1");
