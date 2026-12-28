/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 4.3 defines how a guest passes crash information to its parent. */
#include "tlfs/program.h"

TLFS_GUEST(TL0582)
{
    for (unsigned i = 0; i < 5; ++i)
        wrmsr(MSR_CRASH(i), MARK(i));
    wrmsr(MSR_CRASH_CTL, UINT64_C(1) << 63);
    CHECK_EQ(state->crash_notifications, 1);
    for (unsigned i = 0; i < 5; ++i)
        CHECK_EQ(rdmsr(MSR_CRASH(i)), MARK(i));
}

TLFS_PROGRAM_TEST(TL0582, .features = TLFS_FEATURE_CRASH_MSRS)

REGISTER_TLFS_TEST(TL0582, test,
                   "Crash parameters stay readable after CrashNotify",
                   TLFS_SPEC_V6_0B, "4.3");
