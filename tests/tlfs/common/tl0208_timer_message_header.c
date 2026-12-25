/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 13.3 defines the header of a timer expiration message. */
#include "tlfs/program.h"

TLFS_GUEST(TL0208)
{
    SETUP_SINT1();
    timer_start(0, 1, 0);
    WAIT(message_type(SLOT(PAGE(0), 1)) == TIMER_MESSAGE);
    CHECK_EQ(MESSAGE_SIZE(SLOT(PAGE(0), 1)), 24);
    /* The origination ID. */
    CHECK_EQ(load(SLOT(PAGE(0), 1) + 8), 0);
}

TLFS_PROGRAM_TEST(TL0208, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0208, test,
                   "Timer message has type 0x80000010, payload size 24 and origination ID zero",
                   TLFS_SPEC_V6_0B, "13.3");
