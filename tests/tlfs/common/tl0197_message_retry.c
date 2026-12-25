/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.4 retries the delivery of a queued message after an unspecified time. */
#include "tlfs/program.h"

TLFS_GUEST(TL0197)
{
    SETUP_SINT1();
    QUEUE_SECOND_MESSAGE();
    store32(SLOT(PAGE(0), 1), 0);
    WAIT(message_type(SLOT(PAGE(0), 1)) == TIMER_MESSAGE);
    CHECK_EQ(MESSAGE_TIMER(SLOT(PAGE(0), 1)), 1);
    EXPECT_INTERRUPTS(2);
}

TLFS_PROGRAM_TEST(TL0197, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0197, test, "Queued message arrives in the end without EOI or EOM",
                   TLFS_SPEC_V6_0B, "11.4");
