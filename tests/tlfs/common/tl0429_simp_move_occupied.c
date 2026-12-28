/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.9 delivers messages into the page that SIMP selects. */
#include "tlfs/program.h"

TLFS_GUEST(TL0429)
{
    SETUP_SINT1();
    timer_start(0, 1, 0);
    EXPECT_INTERRUPTS(1);
    wrmsr(MSR_SIMP, PAGE(1) | ENABLE);
    /* Whether the old message moves along is up to the hypervisor. */
    store32(SLOT(PAGE(1), 1), 0);
    wrmsr(MSR_EOM, 0);
    timer_start(1, 1, 0);
    WAIT(message_type(SLOT(PAGE(1), 1)) == TIMER_MESSAGE);
    CHECK_EQ(MESSAGE_TIMER(SLOT(PAGE(1), 1)), 1);
    EXPECT_INTERRUPTS(2);
}

TLFS_PROGRAM_TEST(TL0429, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0429, test,
                   "SIMP moved with an occupied slot keeps delivering into the new page",
                   TLFS_SPEC_V6_0B, "11.9");
