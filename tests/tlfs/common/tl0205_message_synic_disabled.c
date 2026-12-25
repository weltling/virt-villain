/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.8 directs no messages to a VP whose SCONTROL enable bit is clear. */
#include "tlfs/program.h"

TLFS_GUEST(TL0205)
{
    SETUP_SINT1();
    wrmsr(MSR_SCONTROL, 0);
    timer_start(0, 1, 0);
    EXPECT_QUIET();
    CHECK_EQ(message_type(SLOT(PAGE(0), 1)), 0);
}

TLFS_PROGRAM_TEST(TL0205, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0205, test, "Disabled SCONTROL blocks message delivery and the interrupt",
                   TLFS_SPEC_V6_0B, "11.8");
