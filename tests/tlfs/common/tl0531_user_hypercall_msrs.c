/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 8.10 requires CPL 0 for access to the synthetic MSRs, like for every MSR. */
#include "tlfs/program.h"

TLFS_GUEST(TL0531)
{
    /* The privileges are present, so only the privilege level can cause the exception. */
    CHECK_USER_GP(MSR_GUEST_OS_ID);
    CHECK_USER_GP(MSR_HYPERCALL);
}

TLFS_PROGRAM_TEST(TL0531, .privileges = TLFS_HV_ACCESS_HYPERCALL, .user = true)

REGISTER_TLFS_TEST(TL0531, test,
                   "Hypercall MSR access from user mode raises #GP",
                   TLFS_SPEC_V6_0B, "8.10");
