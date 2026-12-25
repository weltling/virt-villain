/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.4 acknowledges the interrupt only when RFLAGS.IF is set. */
#include "tlfs/program.h"

TLFS_GUEST(TL0214)
{
    SETUP_SINT1();
    timer_start(0, 1, 0);
    WAIT(message_type(SLOT(PAGE(0), 1)) == TIMER_MESSAGE);
    WAIT(apic_pending(VECTOR_A));
    delay(QUIET);
    CHECK_EQ(state->interrupts, 0);
    EXPECT_INTERRUPTS(1);
    EXPECT_QUIET();
}

TLFS_PROGRAM_TEST(TL0214, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0214, test,
                   "SINT interrupt stays pending while IF is clear and arrives once after STI",
                   TLFS_SPEC_V6_0B, "11.4");
