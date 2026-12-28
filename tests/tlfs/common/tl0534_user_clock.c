/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 8.10 requires CPL 0 for access to the synthetic MSRs, like for every MSR. */
#include "tlfs/program.h"

TLFS_GUEST(TL0534)
{
    /* The privileges are present, so only the privilege level can cause the exception. */
    CHECK_USER_GP(MSR_CLOCK);
    CHECK_USER_GP(MSR_TSC_PAGE);
}

TLFS_PROGRAM_TEST(TL0534, .privileges = TLFS_ACCESS_CLOCK | TLFS_ACCESS_TSC_PAGE, .user = true)

REGISTER_TLFS_TEST(TL0534, test,
                   "Reference time MSR access from user mode raises #GP",
                   TLFS_SPEC_V6_0B, "8.10");
