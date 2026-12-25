/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.8 allows the guest to drain the queue of a masked SINT with EOM. */
#include "tlfs/program.h"

TLFS_GUEST(TL0201)
{
    SETUP_SINT1();
    wrmsr(MSR_SINT(1), SINT_MASKED | VECTOR_A);
    timer_start(0, 1, 0);
    WAIT(message_type(SLOT(PAGE(0), 1)) == TIMER_MESSAGE);
    timer_start(1, 1, 0);
    EXPECT_QUIET();
    store32(SLOT(PAGE(0), 1), 0);
    wrmsr(MSR_EOM, 0);
    WAIT(message_type(SLOT(PAGE(0), 1)) == TIMER_MESSAGE);
    CHECK_EQ(MESSAGE_TIMER(SLOT(PAGE(0), 1)), 1);
    EXPECT_QUIET();
}

TLFS_PROGRAM_TEST(TL0201, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0201, test, "EOM drains the queue of a masked SINT without an interrupt",
                   TLFS_SPEC_V6_0B, "11.8");
