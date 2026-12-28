/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 12.2 selects between a message and a direct interrupt by the DirectMode
 * field.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0453)
{
    SETUP_SINT1();
    wrmsr(MSR_TIMER_COUNT(0), 1);
    wrmsr(MSR_TIMER_CONFIG(0), TIMER_DIRECT | TIMER_VECTOR(VECTOR_B) | ENABLE);
    EXPECT_INTERRUPTS(1);
    timer_start(0, 1, 0);
    EXPECT_INTERRUPTS(2);
    CHECK_EQ(state->vectors[0], VECTOR_B);
    CHECK_EQ(state->vectors[1], VECTOR_A);
    CHECK_EQ(message_type(SLOT(PAGE(0), 1)), TIMER_MESSAGE);
}

TLFS_PROGRAM_TEST(TL0453, .privileges = SYNIC_TIMERS, .features = TLFS_FEATURE_DIRECT_TIMERS)

REGISTER_TLFS_TEST(TL0453, test,
                   "Timer switched from direct to message mode uses its slot",
                   TLFS_SPEC_V6_0B, "12.2");
