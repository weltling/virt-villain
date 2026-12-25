/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.10 returns HV_STATUS_INVALID_VP_STATE for a VP that already runs. */
#include "tlfs/program.h"

TLFS_GUEST(TL0292)
{
    if (vp == 0) {
        ENABLE_HYPERCALLS();
        start_input(vp);
        CHECK_EQ(STATUS(start_vp1(vp)), 0);
    }
    SYNC();
    if (vp == 0)
        CHECK_EQ(STATUS(start_vp1(vp)), INVALID_VP_STATE);
    SYNC();
}

TLFS_PROGRAM_TEST(TL0292, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_START_VP, .startup = true)

REGISTER_TLFS_TEST(TL0292, test, "Starting a running VP gives INVALID_VP_STATE",
                   TLFS_SPEC_V6_0B, "7.10");
