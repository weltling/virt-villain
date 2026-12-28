/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.5 starts the timer again when the count is written with AutoEnable set. */
#include "tlfs/program.h"

TLFS_HANDLER(TL0448)
{
    uint64_t slot = SLOT(PAGE(0), 1);
    ++SHARED[0];
    SHARED[1] = MESSAGE_EXPIRATION(slot);
    store32(slot, 0);
    wrmsr(MSR_EOM, 0);
    wrmsr(MSR_TIMER_COUNT(0), rdmsr(MSR_CLOCK) + MS);
}

TLFS_GUEST(TL0448)
{
    SETUP_SINT1();
    SET_HANDLER(TL0448);
    wrmsr(MSR_TIMER_CONFIG(0), TIMER_SINT(1) | TIMER_AUTO);
    wrmsr(MSR_TIMER_COUNT(0), rdmsr(MSR_CLOCK) + MS);
    irq_on();
    WAIT(SHARED[0] >= 50);
    irq_off();
    wrmsr(MSR_TIMER_CONFIG(0), 0);
}

TLFS_PROGRAM_TEST(TL0448, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0448, test,
                   "AutoEnable timer restarted from its own handler keeps running",
                   TLFS_SPEC_V6_0B, "12.5");
