/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.9 counts the time that the VP has run in 100 ns units. */
#include "tlfs/program.h"

TLFS_GUEST(TL0527)
{
    CHECK_GP(try_wrmsr(state, MSR_VP_RUNTIME, 0));
    CHECK_GP(try_wrmsr(state, MSR_VP_RUNTIME, rdmsr(MSR_VP_RUNTIME)));
}

TLFS_PROGRAM_TEST(TL0527, .privileges = TLFS_ACCESS_CLOCK | TLFS_ACCESS_VP_RUNTIME)

REGISTER_TLFS_TEST(TL0527, test,
                   "VP runtime rejects writes",
                   TLFS_SPEC_V6_0B, "7.9");
