/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.4 loses the interrupt while the APIC is software disabled. */
#include "tlfs/program.h"

TLFS_GUEST(TL0203)
{
    SETUP_SINT1();
    apic_write(APIC_SPURIOUS, 0xff);
    timer_start(0, 1, 0);
    WAIT(message_type(SLOT(PAGE(0), 1)) == TIMER_MESSAGE);
    apic_enable();
    CHECK_EQ(apic_pending(VECTOR_A), 0);
    EXPECT_QUIET();
}

TLFS_PROGRAM_TEST(TL0203, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0203, test,
                   "Software disabled APIC loses the interrupt but the message is delivered",
                   TLFS_SPEC_V6_0B, "11.4");
