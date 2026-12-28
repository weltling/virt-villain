/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.1 describes periodic timers, which signal on a regular basis. */
#include "tlfs/program.h"

TLFS_HANDLER(TL0438)
{
    uint64_t slot = SLOT(PAGE(0), 1);
    ++SHARED[0];
    SHARED[1] = MESSAGE_EXPIRATION(slot);
    store32(slot, 0);
    wrmsr(MSR_EOM, 0);
}

TLFS_GUEST(TL0438)
{
    enum { PERIOD = 10, PERIODS = 100 };
    SETUP_SINT1();
    SET_HANDLER(TL0438);
    uint64_t start = rdmsr(MSR_CLOCK);
    wrmsr(MSR_TIMER_COUNT(0), PERIOD * MS);
    wrmsr(MSR_TIMER_CONFIG(0), TIMER_SINT(1) | TIMER_PERIODIC | ENABLE);
    irq_on();
    while (rdmsr(MSR_CLOCK) < start + PERIODS * PERIOD * MS)
        halt();
    irq_on();
    irq_off();
    wrmsr(MSR_TIMER_CONFIG(0), 0);
    /* Never more than scheduled. The hypervisor may skip some, but not ten percent. */
    CHECK_LE(SHARED[0], (rdmsr(MSR_CLOCK) - start) / (PERIOD * MS));
    CHECK_GE(SHARED[0], PERIODS * 9 / 10);
}

TLFS_PROGRAM_TEST(TL0438, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0438, test,
                   "Periodic timer keeps its average rate over one second",
                   TLFS_SPEC_V6_0B, "12.1");
