/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.8 allows messages for a VP whenever SCONTROL is enabled. */
#include "tlfs/program.h"

TLFS_GUEST(TL0428)
{
    SETUP_SINT1();
    wrmsr(MSR_SCONTROL, 0);
    CHECK_EQ(rdmsr(MSR_SCONTROL) & ENABLE, 0);
    wrmsr(MSR_SCONTROL, ENABLE);
    timer_start(0, 1, 0);
    WAIT(message_type(SLOT(PAGE(0), 1)) == TIMER_MESSAGE);
    EXPECT_INTERRUPTS(1);
}

TLFS_PROGRAM_TEST(TL0428, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0428, test,
                   "SCONTROL toggled off and on resumes message delivery",
                   TLFS_SPEC_V6_0B, "11.8");
