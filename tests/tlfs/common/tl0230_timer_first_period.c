/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.5 begins the first period when the timer is enabled. */
#include "tlfs/program.h"

TLFS_GUEST(TL0230)
{
    SETUP_SINT1();
    uint64_t period = 20 * MS, start = rdmsr(MSR_CLOCK);
    wrmsr(MSR_TIMER_COUNT(0), period);
    wrmsr(MSR_TIMER_CONFIG(0), TIMER_SINT(1) | TIMER_PERIODIC | ENABLE);
    WAIT(message_type(SLOT(PAGE(0), 1)) == TIMER_MESSAGE);
    CHECK_GE(MESSAGE_DELIVERY(SLOT(PAGE(0), 1)), start + period);
}

TLFS_PROGRAM_TEST(TL0230, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0230, test, "First periodic expiration is not before one period after enable",
                   TLFS_SPEC_V6_0B, "12.5");
