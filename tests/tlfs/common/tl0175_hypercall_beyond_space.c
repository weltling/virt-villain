/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.13 raises #GP when the hypercall page is moved beyond the GPA space. */
#include "tlfs/program.h"

TLFS_GUEST(TL0175)
{
    ENABLE_HYPERCALLS();
    uint64_t before = rdmsr(MSR_HYPERCALL);
    CHECK_GP(try_wrmsr(state, MSR_HYPERCALL, GPA_LIMIT | ENABLE));
    CHECK_EQ(rdmsr(MSR_HYPERCALL), before);
}

TLFS_PROGRAM_TEST(TL0175, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0175, test,
                   "Hypercall MSR write beyond the GPA space raises #GP and keeps the old value",
                   TLFS_SPEC_V6_0B, "3.13");
