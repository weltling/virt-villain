/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.5 keeps a periodic timer running only until it is disabled. */
#include "tlfs/program.h"

TLFS_GUEST(TL0232)
{
    SETUP_SINT1();
    wrmsr(MSR_TIMER_COUNT(0), 2 * MS);
    wrmsr(MSR_TIMER_CONFIG(0), TIMER_SINT(1) | TIMER_PERIODIC | ENABLE);
    WAIT(message_type(SLOT(PAGE(0), 1)) == TIMER_MESSAGE);
    wrmsr(MSR_TIMER_CONFIG(0), 0);
    /* Drain an expiration that was queued before the timer stopped. */
    for (unsigned i = 0; i < 2; ++i) {
        store32(SLOT(PAGE(0), 1), 0);
        wrmsr(MSR_EOM, 0);
        irq_on();
        delay(QUIET);
        irq_off();
    }
    store32(SLOT(PAGE(0), 1), 0);
    EXPECT_QUIET();
    CHECK_EQ(message_type(SLOT(PAGE(0), 1)), 0);
}

TLFS_PROGRAM_TEST(TL0232, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0232, test, "Disabled periodic timer stops raising interrupts",
                   TLFS_SPEC_V6_0B, "12.5");
