/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 8.10 gives #GP for an MSR without its privilege when the parent installs no
 * intercept.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0133)
{
    uint64_t value;
    for (unsigned i = 0; i < 5; ++i) {
        CHECK_GP(try_rdmsr(state, MSR_CRASH(i), &value));
        CHECK_GP(try_wrmsr(state, MSR_CRASH(i), i));
    }
    CHECK_GP(try_rdmsr(state, MSR_CRASH_CTL, &value));
    CHECK_GP(try_wrmsr(state, MSR_CRASH_CTL, UINT64_C(1) << 63));
    CHECK_EQ(state->crash_notifications, 0);
}

TLFS_PROGRAM_TEST(TL0133, .withheld_features = TLFS_FEATURE_CRASH_MSRS)

REGISTER_TLFS_TEST(TL0133, test, "Crash MSR access raises #GP without the crash MSR feature",
                   TLFS_SPEC_V6_0B, "8.10");
