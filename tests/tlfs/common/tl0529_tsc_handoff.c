/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 8.7 virtualizes the TSC, which must not run backward between VPs. */
#include "tlfs/program.h"

TLFS_GUEST(TL0529)
{
    for (uint64_t i = vp; i < 20000; i += 2) {
        WAIT(SHARED[0] == i);
        uint64_t now = rdtsc();
        CHECK_GE(now, SHARED[1]);
        SHARED[1] = now;
        SHARED[0] = i + 1;
    }
}

TLFS_PROGRAM_TEST(TL0529, .vps = 2)

REGISTER_TLFS_TEST(TL0529, test,
                   "TSC stays monotonic between VPs in a handoff",
                   TLFS_SPEC_V6_0B, "8.7");
