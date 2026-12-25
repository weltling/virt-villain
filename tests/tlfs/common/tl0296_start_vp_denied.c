/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 7.10 returns HV_STATUS_ACCESS_DENIED without the StartVirtualProcessor
 * privilege.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0296)
{
    ENABLE_HYPERCALLS();
    start_input(vp);
    uint64_t result = start_vp1(vp);
    NEED_CALL(result);
    CHECK_EQ(STATUS(result), ACCESS_DENIED);
}

TLFS_PROGRAM_TEST(TL0296, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .withheld_calls = TLFS_ACCESS_START_VP)

REGISTER_TLFS_TEST(TL0296, test,
                   "Starting a VP returns ACCESS_DENIED without StartVirtualProcessor",
                   TLFS_SPEC_V6_0B, "7.10");
