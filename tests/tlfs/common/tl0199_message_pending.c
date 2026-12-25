/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 11.10 sets MessagePending upon delivery or later while more messages are
 * queued.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0199)
{
    SETUP_SINT1();
    QUEUE_SECOND_MESSAGE();
    WAIT(MESSAGE_PENDING(SLOT(PAGE(0), 1)));
}

TLFS_PROGRAM_TEST(TL0199, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0199, test, "MessagePending becomes set while a second message waits",
                   TLFS_SPEC_V6_0B, "11.10");
