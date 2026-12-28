/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.5 keeps a periodic timer running only until it is disabled. */
#include "tlfs/program.h"

TLFS_HANDLER(TL0449)
{
    uint64_t slot = SLOT(PAGE(0), 1);
    if (++SHARED[0] == 5)
        wrmsr(MSR_TIMER_CONFIG(0), 0);
    store32(slot, 0);
    wrmsr(MSR_EOM, 0);
}

TLFS_GUEST(TL0449)
{
    SETUP_SINT1();
    SET_HANDLER(TL0449);
    wrmsr(MSR_TIMER_COUNT(0), MS);
    wrmsr(MSR_TIMER_CONFIG(0), TIMER_SINT(1) | TIMER_PERIODIC | ENABLE);
    irq_on();
    WAIT(SHARED[0] == 5);
    delay(QUIET);
    irq_off();
    /* One expiration can have been queued before the timer stopped. */
    CHECK_LE(SHARED[0], 6);
    CHECK_EQ(rdmsr(MSR_TIMER_CONFIG(0)) & ENABLE, 0);
}

TLFS_PROGRAM_TEST(TL0449, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0449, test,
                   "Timer stopped from its own handler stays stopped",
                   TLFS_SPEC_V6_0B, "12.5");
