/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.5 cancels the expiration of a timer that is disabled before its deadline. */
#include "tlfs/program.h"

TLFS_GUEST(TL0223)
{
    SETUP_SINT1();
    uint64_t deadline = timer_start(0, 1, 50 * MS);
    wrmsr(MSR_TIMER_CONFIG(0), 0);
    irq_on();
    WAIT_CLOCK(deadline + 20 * MS);
    irq_off();
    CHECK_EQ(state->interrupts, 0);
    CHECK_EQ(message_type(SLOT(PAGE(0), 1)), 0);
}

TLFS_PROGRAM_TEST(TL0223, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0223, test, "Disabling a timer before its deadline cancels the expiration",
                   TLFS_SPEC_V6_0B, "12.5");
