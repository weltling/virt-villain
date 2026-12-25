/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.8 makes a write to EOM with empty queues a no-op. */
#include "tlfs/program.h"

TLFS_GUEST(TL0213)
{
    SETUP_SINT1();
    wrmsr(MSR_EOM, 0);
    EXPECT_QUIET();
    for (unsigned i = 0; i < TLFS_STATE_PAGE; i += 8)
        CHECK_EQ(load(PAGE(0) + i), 0);
}

TLFS_PROGRAM_TEST(TL0213, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0213, test, "EOM with empty queues changes no slot and raises no interrupt",
                   TLFS_SPEC_V6_0B, "11.8");
