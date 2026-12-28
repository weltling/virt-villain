/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.4 leaves a used slot alone apart from the message flags. */
#include "tlfs/program.h"

TLFS_GUEST(TL0434)
{
    uint64_t before[32];
    SETUP_SINT1();
    timer_start(0, 1, 0);
    EXPECT_INTERRUPTS(1);
    for (unsigned i = 0; i < 32; ++i)
        before[i] = load(SLOT(PAGE(0), 1) + 8 * i);
    timer_start(1, 1, 0);
    EXPECT_QUIET();
    CHECK_EQ(message_type(SLOT(PAGE(0), 1)), TIMER_MESSAGE);
    CHECK_EQ(MESSAGE_SIZE(SLOT(PAGE(0), 1)), 24);
    /* The first quadword holds the flags. */
    for (unsigned i = 1; i < 32; ++i)
        CHECK_EQ(load(SLOT(PAGE(0), 1) + 8 * i), before[i]);
}

TLFS_PROGRAM_TEST(TL0434, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0434, test,
                   "Message payload stays intact while a second message waits",
                   TLFS_SPEC_V6_0B, "11.4");
