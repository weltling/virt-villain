/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 4.2.2 requires #GP for an access to this MSR without the privilege. */
#include "tlfs/program.h"

TLFS_GUEST(TL0131)
{
    uint64_t value;
    CHECK_GP(try_rdmsr(state, MSR_RESET, &value));
    CHECK_GP(try_wrmsr(state, MSR_RESET, 1));
    CHECK_EQ(SHARED[SHARED_RESETS], 0);
}

TLFS_PROGRAM_TEST(TL0131, .withheld = TLFS_ACCESS_RESET)

REGISTER_TLFS_TEST(TL0131, test,
                   "Reset MSR raises #GP without AccessResetReg and the guest runs on",
                   TLFS_SPEC_V6_0B, "4.2.2");
