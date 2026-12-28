/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 8.10 requires CPL 0 for access to the synthetic MSRs, like for every MSR. */
#include "tlfs/program.h"

TLFS_GUEST(TL0532)
{
    /* The privileges are present, so only the privilege level can cause the exception. */
    CHECK_USER_GP(MSR_SCONTROL);
    CHECK_USER_GP(MSR_SIEFP);
    CHECK_USER_GP(MSR_SIMP);
    CHECK_USER_GP(MSR_EOM);
    CHECK_USER_GP(MSR_SINT(0));
    CHECK_USER_GP(MSR_SINT(15));
}

TLFS_PROGRAM_TEST(TL0532, .privileges = TLFS_ACCESS_SYNIC, .user = true)

REGISTER_TLFS_TEST(TL0532, test,
                   "SynIC MSR access from user mode raises #GP",
                   TLFS_SPEC_V6_0B, "8.10");
