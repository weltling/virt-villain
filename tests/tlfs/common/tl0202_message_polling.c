/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.8 unmasks a polling SINT but generates no interrupt. */
#include "tlfs/program.h"

TLFS_GUEST(TL0202)
{
    SETUP_SINT1();
    wrmsr(MSR_SINT(1), SINT_POLLING | VECTOR_A);
    timer_start(0, 1, 0);
    WAIT(message_type(SLOT(PAGE(0), 1)) == TIMER_MESSAGE);
    EXPECT_QUIET();
}

TLFS_PROGRAM_TEST(TL0202, .privileges = SYNIC_TIMERS, .features = TLFS_FEATURE_SINT_POLLING)

REGISTER_TLFS_TEST(TL0202, test, "Polling SINT receives the message but raises no interrupt",
                   TLFS_SPEC_V6_0B, "11.8");
