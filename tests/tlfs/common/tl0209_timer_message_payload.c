/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 13.3 reports the timer index and the expected expiration time. */
#include "tlfs/program.h"

TLFS_GUEST(TL0209)
{
    SETUP_SINT1();
    uint64_t deadline = timer_start(2, 1, 5 * MS);
    WAIT(message_type(SLOT(PAGE(0), 1)) == TIMER_MESSAGE);
    CHECK_EQ(MESSAGE_TIMER(SLOT(PAGE(0), 1)), 2);
    CHECK_EQ(MESSAGE_EXPIRATION(SLOT(PAGE(0), 1)), deadline);
}

TLFS_PROGRAM_TEST(TL0209, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0209, test,
                   "Timer message reports the timer index and the programmed expiration time",
                   TLFS_SPEC_V6_0B, "13.3");
