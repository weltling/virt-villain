/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 8.10 requires CPL 0 for access to the synthetic MSRs, like for every MSR. */
#include "tlfs/program.h"

TLFS_GUEST(TL0533)
{
    /* The privileges are present, so only the privilege level can cause the exception. */
    CHECK_USER_GP(MSR_TIMER_CONFIG(0));
    CHECK_USER_GP(MSR_TIMER_COUNT(0));
    CHECK_USER_GP(MSR_TIMER_CONFIG(3));
    CHECK_USER_GP(MSR_TIMER_COUNT(3));
}

TLFS_PROGRAM_TEST(TL0533, .privileges = SYNIC_TIMERS, .user = true)

REGISTER_TLFS_TEST(TL0533, test,
                   "Timer MSR access from user mode raises #GP",
                   TLFS_SPEC_V6_0B, "8.10");
