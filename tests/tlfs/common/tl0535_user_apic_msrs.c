/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 8.10 requires CPL 0 for access to the synthetic MSRs, like for every MSR. */
#include "tlfs/program.h"

TLFS_GUEST(TL0535)
{
    /* The privileges are present, so only the privilege level can cause the exception. */
    CHECK_USER_GP(MSR_EOI);
    CHECK_USER_GP(MSR_ICR);
    CHECK_USER_GP(MSR_TPR);
    CHECK_USER_GP(MSR_ASSIST);
}

TLFS_PROGRAM_TEST(TL0535, .privileges = TLFS_ACCESS_APIC, .user = true)

REGISTER_TLFS_TEST(TL0535, test,
                   "APIC MSR access from user mode raises #GP",
                   TLFS_SPEC_V6_0B, "8.10");
