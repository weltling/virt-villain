/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.10 returns HV_STATUS_INVALID_VP_INDEX for a VP that does not exist. */
#include "tlfs/program.h"

TLFS_GUEST(TL0293)
{
    ENABLE_HYPERCALLS();
    start_input(vp);
    store(INPUT(vp) + 8, 100);
    CHECK_EQ(STATUS(start_vp1(vp)), INVALID_VP_INDEX);
}

TLFS_PROGRAM_TEST(TL0293, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_START_VP)

REGISTER_TLFS_TEST(TL0293, test, "Starting an unknown VP index gives INVALID_VP_INDEX",
                   TLFS_SPEC_V6_0B, "7.10");
