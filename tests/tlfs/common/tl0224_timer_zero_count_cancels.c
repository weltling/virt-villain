/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.5 stops a timer when its count register is set to zero. */
#include "tlfs/program.h"

TLFS_GUEST(TL0224)
{
    SETUP_SINT1();
    uint64_t deadline = timer_start(0, 1, 50 * MS);
    wrmsr(MSR_TIMER_COUNT(0), 0);
    CHECK_EQ(rdmsr(MSR_TIMER_CONFIG(0)) & ENABLE, 0);
    irq_on();
    WAIT_CLOCK(deadline + 20 * MS);
    irq_off();
    CHECK_EQ(state->interrupts, 0);
    CHECK_EQ(message_type(SLOT(PAGE(0), 1)), 0);
}

TLFS_PROGRAM_TEST(TL0224, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0224, test, "Writing count zero cancels a pending one shot timer",
                   TLFS_SPEC_V6_0B, "12.5");
