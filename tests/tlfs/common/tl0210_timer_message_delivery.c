/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 13.3 reports the time at which the message was placed into its slot. */
#include "tlfs/program.h"

TLFS_GUEST(TL0210)
{
    SETUP_SINT1();
    uint64_t deadline = timer_start(0, 1, 5 * MS);
    WAIT(message_type(SLOT(PAGE(0), 1)) == TIMER_MESSAGE);
    uint64_t now = rdmsr(MSR_CLOCK);
    CHECK_GE(MESSAGE_DELIVERY(SLOT(PAGE(0), 1)), deadline);
    CHECK_LE(MESSAGE_DELIVERY(SLOT(PAGE(0), 1)), now);
}

TLFS_PROGRAM_TEST(TL0210, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0210, test, "Delivery time lies between the expiration and a later clock read",
                   TLFS_SPEC_V6_0B, "13.3");
