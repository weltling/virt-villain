/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.1 returns increasing values as seen by all VPs of a partition. */
#include "tlfs/program.h"

TLFS_GUEST(TL0276)
{
    SYNC();
    for (unsigned i = 0; i < 50000; ++i) {
        uint64_t other = SHARED[!vp], now = rdmsr(MSR_CLOCK);
        CHECK_GE(now, other);
        CHECK_GE(now, SHARED[vp]);
        SHARED[vp] = now;
    }
}

TLFS_PROGRAM_TEST(TL0276, .vps = 2, .privileges = TLFS_ACCESS_CLOCK)

REGISTER_TLFS_TEST(TL0276, test,
                   "Reference counter never goes backward between VPs that read it in parallel",
                   TLFS_SPEC_V6_0B, "12.1");
