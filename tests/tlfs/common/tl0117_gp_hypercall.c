/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 4.2.2 requires #GP for an access to this MSR without the privilege. */
#include "tlfs/program.h"

TLFS_GUEST(TL0117)
{
    uint64_t value;
    CHECK_GP(try_rdmsr(state, MSR_HYPERCALL, &value));
    CHECK_GP(try_wrmsr(state, MSR_HYPERCALL, 0));
}

TLFS_PROGRAM_TEST(TL0117, .withheld = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0117, test,
                   "Hypercall MSR read and write raise #GP without AccessHypercallMsrs",
                   TLFS_SPEC_V6_0B, "4.2.2");
