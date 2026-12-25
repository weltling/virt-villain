/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 4.2.2 requires #GP for an access to this MSR without the privilege. */
#include "tlfs/program.h"

TLFS_GUEST(TL0127)
{
    uint64_t value;
    for (unsigned i = 0; i < 4; ++i) {
        CHECK_GP(try_rdmsr(state, MSR_TIMER_COUNT(i), &value));
        CHECK_GP(try_wrmsr(state, MSR_TIMER_COUNT(i), 0));
    }
}

TLFS_PROGRAM_TEST(TL0127, .withheld = TLFS_ACCESS_TIMER)

REGISTER_TLFS_TEST(TL0127, test, "All timer count MSRs raise #GP without AccessSyntheticTimerRegs",
                   TLFS_SPEC_V6_0B, "4.2.2");
