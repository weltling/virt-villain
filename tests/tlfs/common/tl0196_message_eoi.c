/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.4 scans the message queue when the guest writes the APIC EOI register. */
#include "tlfs/program.h"

TLFS_GUEST(TL0196)
{
    SETUP_SINT1();
    state->eoi = TLFS_EOI_NONE;
    QUEUE_SECOND_MESSAGE();
    CHECK_EQ(apic_in_service(VECTOR_A), 1);
    store32(SLOT(PAGE(0), 1), 0);
    apic_write(APIC_EOI, 0);
    WAIT(message_type(SLOT(PAGE(0), 1)) == TIMER_MESSAGE);
    CHECK_EQ(MESSAGE_TIMER(SLOT(PAGE(0), 1)), 1);
    EXPECT_INTERRUPTS(2);
}

TLFS_PROGRAM_TEST(TL0196, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0196, test,
                   "Clearing the slot and writing the APIC EOI delivers the queued message",
                   TLFS_SPEC_V6_0B, "11.4");
