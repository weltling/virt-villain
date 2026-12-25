/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 7.10 returns HV_STATUS_INVALID_REGISTER_VALUE for a register value that is
 * not valid.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0295)
{
    if (vp == 0) {
        ENABLE_HYPERCALLS();
        start_input(vp);
        /* Paging requires protected mode. */
        store(INPUT(vp) + START_CR0, 0x80010032);
        CHECK_EQ(STATUS(start_vp1(vp)), INVALID_REGISTER_VALUE);
        store(INPUT(vp) + START_CR0, 0x80010033);
        CHECK_EQ(STATUS(start_vp1(vp)), 0);
    }
    SYNC();
}

TLFS_PROGRAM_TEST(TL0295, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_START_VP, .startup = true)

REGISTER_TLFS_TEST(TL0295, test,
                   "Starting a VP with PG set and PE clear gives INVALID_REGISTER_VALUE",
                   TLFS_SPEC_V6_0B, "7.10");
