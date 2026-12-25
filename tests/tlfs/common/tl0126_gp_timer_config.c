/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 4.2.2 requires #GP for an access to this MSR without the privilege. */
#include "tlfs/program.h"

TLFS_GUEST(TL0126)
{
    uint64_t value;
    for (unsigned i = 0; i < 4; ++i) {
        CHECK_GP(try_rdmsr(state, MSR_TIMER_CONFIG(i), &value));
        CHECK_GP(try_wrmsr(state, MSR_TIMER_CONFIG(i), 0));
    }
}

TLFS_PROGRAM_TEST(TL0126, .withheld = TLFS_ACCESS_TIMER)

REGISTER_TLFS_TEST(TL0126, test,
                   "All timer configuration MSRs raise #GP without AccessSyntheticTimerRegs",
                   TLFS_SPEC_V6_0B, "4.2.2");
