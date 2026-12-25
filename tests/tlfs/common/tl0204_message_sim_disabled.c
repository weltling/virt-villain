/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.4 keeps a message queued while the SIM page is disabled. */
#include "tlfs/program.h"

TLFS_GUEST(TL0204)
{
    SETUP_SINT1();
    wrmsr(MSR_SIMP, PAGE(0));
    timer_start(0, 1, 0);
    EXPECT_QUIET();
    wrmsr(MSR_SIMP, PAGE(0) | ENABLE);
    wrmsr(MSR_EOM, 0);
    WAIT(message_type(SLOT(PAGE(0), 1)) == TIMER_MESSAGE);
    EXPECT_INTERRUPTS(1);
}

TLFS_PROGRAM_TEST(TL0204, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0204, test, "Message waits while the SIM page is disabled",
                   TLFS_SPEC_V6_0B, "11.4");
