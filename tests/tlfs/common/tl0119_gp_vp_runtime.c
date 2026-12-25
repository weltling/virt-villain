/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 4.2.2 requires #GP for an access to this MSR without the privilege. */
#include "tlfs/program.h"

TLFS_GUEST(TL0119)
{
    uint64_t value;
    CHECK_GP(try_rdmsr(state, MSR_VP_RUNTIME, &value));
}

TLFS_PROGRAM_TEST(TL0119, .withheld = TLFS_ACCESS_VP_RUNTIME)

REGISTER_TLFS_TEST(TL0119, test, "VP runtime MSR read raises #GP without AccessVpRunTimeReg",
                   TLFS_SPEC_V6_0B, "4.2.2");
