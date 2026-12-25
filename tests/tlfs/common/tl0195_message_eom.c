/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 11.4 delivers a queued message when the guest writes EOM after emptying the
 * slot.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0195)
{
    SETUP_SINT1();
    QUEUE_SECOND_MESSAGE();
    store32(SLOT(PAGE(0), 1), 0);
    wrmsr(MSR_EOM, 0);
    WAIT(message_type(SLOT(PAGE(0), 1)) == TIMER_MESSAGE);
    CHECK_EQ(MESSAGE_TIMER(SLOT(PAGE(0), 1)), 1);
    EXPECT_INTERRUPTS(2);
}

TLFS_PROGRAM_TEST(TL0195, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0195, test, "EOM delivers the queued message with an interrupt",
                   TLFS_SPEC_V6_0B, "11.4");
