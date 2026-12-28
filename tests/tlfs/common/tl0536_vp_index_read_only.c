/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b appendix C lists the VP index MSR as read only. */
#include "tlfs/program.h"

TLFS_GUEST(TL0536)
{
    CHECK_GP(try_wrmsr(state, MSR_VP_INDEX, vp));
    CHECK_GP(try_wrmsr(state, MSR_VP_INDEX, !vp));
    CHECK_EQ(rdmsr(MSR_VP_INDEX), vp);
}

TLFS_PROGRAM_TEST(TL0536, .vps = 2, .privileges = TLFS_HV_ACCESS_VP_INDEX)

REGISTER_TLFS_TEST(TL0536, test,
                   "VP index MSR rejects writes",
                   TLFS_SPEC_V6_0B, "App. C");
