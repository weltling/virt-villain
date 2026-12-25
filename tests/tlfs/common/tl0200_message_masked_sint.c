/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.4 loses the interrupt of a masked SINT but still delivers the message. */
#include "tlfs/program.h"

TLFS_GUEST(TL0200)
{
    SETUP_SINT1();
    wrmsr(MSR_SINT(1), SINT_MASKED | VECTOR_A);
    timer_start(0, 1, 0);
    WAIT(message_type(SLOT(PAGE(0), 1)) == TIMER_MESSAGE);
    EXPECT_QUIET();
}

TLFS_PROGRAM_TEST(TL0200, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0200, test, "Masked SINT still receives the message but raises no interrupt",
                   TLFS_SPEC_V6_0B, "11.4");
