/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.4 keeps one message queue for each SINT. */
#include "tlfs/program.h"

TLFS_GUEST(TL0206)
{
    SETUP_SINT1();
    wrmsr(MSR_SINT(2), VECTOR_B);
    QUEUE_SECOND_MESSAGE();
    timer_start(2, 2, 0);
    WAIT(message_type(SLOT(PAGE(0), 2)) == TIMER_MESSAGE);
    CHECK_EQ(MESSAGE_TIMER(SLOT(PAGE(0), 2)), 2);
    EXPECT_INTERRUPTS(2);
    CHECK_EQ(state->vectors[1], VECTOR_B);
}

TLFS_PROGRAM_TEST(TL0206, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0206, test, "Occupied slot of one SINT does not delay another SINT",
                   TLFS_SPEC_V6_0B, "11.4");
