/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.4 keeps a message queued without an interrupt while its slot is in use. */
#include "tlfs/program.h"

TLFS_GUEST(TL0194)
{
    SETUP_SINT1();
    QUEUE_SECOND_MESSAGE();
    CHECK_EQ(MESSAGE_TIMER(SLOT(PAGE(0), 1)), 0);
}

TLFS_PROGRAM_TEST(TL0194, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0194, test, "Occupied slot queues the second message without an interrupt",
                   TLFS_SPEC_V6_0B, "11.4");
