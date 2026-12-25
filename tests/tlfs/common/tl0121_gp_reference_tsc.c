/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 8.10 gives #GP for an MSR without its privilege when the parent installs no
 * intercept.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0121)
{
    uint64_t value;
    CHECK_GP(try_rdmsr(state, MSR_TSC_PAGE, &value));
    CHECK_GP(try_wrmsr(state, MSR_TSC_PAGE, 0));
}

TLFS_PROGRAM_TEST(TL0121, .withheld = TLFS_ACCESS_TSC_PAGE)

REGISTER_TLFS_TEST(TL0121, test,
                   "Reference TSC MSR access raises #GP without AccessPartitionReferenceTsc",
                   TLFS_SPEC_V6_0B, "8.10");
