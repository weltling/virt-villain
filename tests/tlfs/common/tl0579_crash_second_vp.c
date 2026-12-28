/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 4.3 defines how a guest passes crash information to its parent. */
#include "tlfs/program.h"

TLFS_GUEST(TL0579)
{
    if (vp == 1) {
        for (unsigned i = 0; i < 5; ++i)
            wrmsr(MSR_CRASH(i), MARK(i));
        wrmsr(MSR_CRASH_CTL, UINT64_C(1) << 63);
    }
    SYNC();
    CHECK_EQ(state->crash_notifications, vp);
    for (unsigned i = 0; vp == 1 && i < 5; ++i)
        CHECK_EQ(state->crash[i], MARK(i));
}

TLFS_PROGRAM_TEST(TL0579, .vps = 2, .features = TLFS_FEATURE_CRASH_MSRS)

REGISTER_TLFS_TEST(TL0579, test,
                   "CrashNotify from VP1 reaches the parent",
                   TLFS_SPEC_V6_0B, "4.3");
