/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 4.2.2 requires #GP for an access to this MSR without the privilege. */
#include "tlfs/program.h"

TLFS_GUEST(TL0118)
{
    uint64_t value;
    CHECK_GP(try_rdmsr(state, MSR_VP_INDEX, &value));
}

TLFS_PROGRAM_TEST(TL0118, .withheld = TLFS_HV_ACCESS_VP_INDEX)

REGISTER_TLFS_TEST(TL0118, test,
                   "VP index MSR read raises #GP without AccessVpIndex on every provider",
                   TLFS_SPEC_V6_0B, "4.2.2");
