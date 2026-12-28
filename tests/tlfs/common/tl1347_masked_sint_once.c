/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.5 completes a one shot timer when its message is in the slot. */
#include "tlfs/program.h"

TLFS_GUEST(TL1347)
{
    SETUP_SINT1();
    wrmsr(MSR_SINT(1), SINT_MASKED | VECTOR_A);
    timer_start(0, 1, 0);
    WAIT(message_type(SLOT(PAGE(0), 1)) == TIMER_MESSAGE);
    store32(SLOT(PAGE(0), 1), 0);
    wrmsr(MSR_EOM, 0);
    EXPECT_QUIET();
    CHECK_EQ(message_type(SLOT(PAGE(0), 1)), 0);
    CHECK_EQ(rdmsr(MSR_TIMER_CONFIG(0)) & ENABLE, 0);
}

TLFS_PROGRAM_TEST(TL1347, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL1347, test,
                   "Timer message to a masked SINT arrives once",
                   TLFS_SPEC_V6_0B, "12.5");
