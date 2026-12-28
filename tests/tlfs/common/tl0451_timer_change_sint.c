/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.5 allows changes to a timer while it is disabled. */
#include "tlfs/program.h"

TLFS_GUEST(TL0451)
{
    SETUP_SINT1();
    wrmsr(MSR_SINT(2), VECTOR_B);
    timer_start(0, 1, 0);
    EXPECT_INTERRUPTS(1);
    WAIT_EXPIRED(0);
    timer_start(0, 2, 0);
    WAIT(message_type(SLOT(PAGE(0), 2)) == TIMER_MESSAGE);
    EXPECT_INTERRUPTS(2);
    CHECK_EQ(state->vectors[1], VECTOR_B);
}

TLFS_PROGRAM_TEST(TL0451, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0451, test,
                   "Timer switched to another SINT while disabled uses the new slot",
                   TLFS_SPEC_V6_0B, "12.5");
