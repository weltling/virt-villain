/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.8 loses the interrupt of a message that arrives while the SINT is masked. */
#include "tlfs/program.h"

TLFS_GUEST(TL0424)
{
    SETUP_SINT1();
    wrmsr(MSR_SINT(1), SINT_MASKED | VECTOR_A);
    timer_start(0, 1, 0);
    WAIT(message_type(SLOT(PAGE(0), 1)) == TIMER_MESSAGE);
    wrmsr(MSR_SINT(1), VECTOR_A);
    EXPECT_QUIET();
    CHECK_EQ(message_type(SLOT(PAGE(0), 1)), TIMER_MESSAGE);
}

TLFS_PROGRAM_TEST(TL0424, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0424, test,
                   "Unmasking a SINT raises no interrupt for an old message",
                   TLFS_SPEC_V6_0B, "11.8");
