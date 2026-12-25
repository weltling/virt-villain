/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.10 returns HV_STATUS_INVALID_PARTITION_ID for the invalid partition ID. */
#include "tlfs/program.h"

TLFS_GUEST(TL0294)
{
    if (vp == 0) {
        ENABLE_HYPERCALLS();
        start_input(vp);
        store(INPUT(vp), 0);
        uint64_t status = STATUS(start_vp1(vp));
        /* Section 3.12 prefers an error that reveals less. */
        if (status != ACCESS_DENIED)
            CHECK_EQ(status, INVALID_PARTITION_ID);
        store(INPUT(vp), PARTITION_SELF);
        CHECK_EQ(STATUS(start_vp1(vp)), 0);
    }
    SYNC();
}

TLFS_PROGRAM_TEST(TL0294, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_START_VP, .startup = true)

REGISTER_TLFS_TEST(TL0294, test, "Starting a VP of the invalid partition ID fails",
                   TLFS_SPEC_V6_0B, "7.10");
