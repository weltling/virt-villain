/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.4 may copy only the bytes that belong to the message. */
#include "tlfs/program.h"

TLFS_GUEST(TL0463)
{
    SETUP_SINT1();
    timer_start(0, 1, 0);
    WAIT(message_type(SLOT(PAGE(0), 1)) == TIMER_MESSAGE);
    CHECK_EQ(MESSAGE_SIZE(SLOT(PAGE(0), 1)), 24);
    /* The neighboring slots must stay untouched. */
    for (unsigned i = 0; i < 256; i += 8) {
        CHECK_EQ(load(SLOT(PAGE(0), 0) + i), 0);
        CHECK_EQ(load(SLOT(PAGE(0), 2) + i), 0);
    }
}

TLFS_PROGRAM_TEST(TL0463, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0463, test,
                   "Timer message leaves the neighboring slots alone",
                   TLFS_SPEC_V6_0B, "11.4");
