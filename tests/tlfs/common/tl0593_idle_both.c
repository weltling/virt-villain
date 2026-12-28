/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 7.5 returns from the read when an interrupt or another event ends the idle
 * state.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0593)
{
    synic_enable(PAGE(vp));
    wrmsr(MSR_SINT(1), VECTOR_A);
    SYNC();
    uint64_t deadline = timer_start(0, 1, (vp + 1) * 50 * MS);
    irq_on();
    while (!state->interrupts)
        rdmsr(MSR_GUEST_IDLE);
    irq_off();
    CHECK_GE(rdmsr(MSR_CLOCK), deadline);
    CHECK_LT(rdmsr(MSR_CLOCK), deadline + 1000 * MS);
    SYNC();
}

TLFS_PROGRAM_TEST(TL0593, .vps = 2, .privileges = SYNIC_TIMERS | TLFS_ACCESS_GUEST_IDLE)

REGISTER_TLFS_TEST(TL0593, test,
                   "Both VPs idle at the same time and wake separately",
                   TLFS_SPEC_V6_0B, "7.5");
