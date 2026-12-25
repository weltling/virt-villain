/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.5 skips expirations that the hypervisor cannot deliver in time. */
#include "tlfs/program.h"

TLFS_GUEST(TL0222)
{
    enum { ROUNDS = 1000 };
    SETUP_SINT1();
    wrmsr(MSR_TIMER_COUNT(0), 1);
    wrmsr(MSR_TIMER_CONFIG(0), TIMER_SINT(1) | TIMER_PERIODIC | ENABLE);
    irq_on();
    for (unsigned i = 0; i < ROUNDS; ++i) {
        store32(SLOT(PAGE(0), 1), 0);
        wrmsr(MSR_EOM, 0);
    }
    WAIT(state->interrupts);
    wrmsr(MSR_TIMER_CONFIG(0), 0);
    irq_off();
    CHECK_EQ(rdmsr(MSR_TIMER_CONFIG(0)) & ENABLE, 0);
}

TLFS_PROGRAM_TEST(TL0222, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0222, test,
                   "Periodic timer with a period of one unit lets the VP progress and disable it",
                   TLFS_SPEC_V6_0B, "12.5");
