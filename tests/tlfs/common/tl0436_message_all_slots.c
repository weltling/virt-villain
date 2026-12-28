/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.9 provides one message slot for each SINT. */
#include "tlfs/program.h"

TLFS_GUEST(TL0436)
{
    synic_enable(PAGE(0));
    for (unsigned sint = 1; sint < 16; ++sint) {
        wrmsr(MSR_SINT(sint), VECTOR_A + sint);
        timer_start(0, sint, 0);
        WAIT(message_type(SLOT(PAGE(0), sint)) == TIMER_MESSAGE);
        WAIT_EXPIRED(0);
    }
    EXPECT_INTERRUPTS(15);
    for (unsigned sint = 1; sint < 16; ++sint)
        CHECK_EQ(message_type(SLOT(PAGE(0), sint)), TIMER_MESSAGE);
}

TLFS_PROGRAM_TEST(TL0436, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0436, test,
                   "All fifteen SINT slots can be occupied at once",
                   TLFS_SPEC_V6_0B, "11.9");
