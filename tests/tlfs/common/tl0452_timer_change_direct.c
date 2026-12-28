/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 12.2 selects between a message and a direct interrupt by the DirectMode
 * field.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0452)
{
    SETUP_SINT1();
    timer_start(0, 1, 0);
    EXPECT_INTERRUPTS(1);
    store32(SLOT(PAGE(0), 1), 0);
    wrmsr(MSR_EOM, 0);
    WAIT_EXPIRED(0);
    wrmsr(MSR_TIMER_COUNT(0), 1);
    wrmsr(MSR_TIMER_CONFIG(0), TIMER_DIRECT | TIMER_VECTOR(VECTOR_B) | ENABLE);
    EXPECT_INTERRUPTS(2);
    CHECK_EQ(state->vectors[1], VECTOR_B);
    CHECK_EQ(message_type(SLOT(PAGE(0), 1)), 0);
}

TLFS_PROGRAM_TEST(TL0452, .privileges = SYNIC_TIMERS, .features = TLFS_FEATURE_DIRECT_TIMERS)

REGISTER_TLFS_TEST(TL0452, test,
                   "Timer switched from message to direct mode uses its vector",
                   TLFS_SPEC_V6_0B, "12.2");
