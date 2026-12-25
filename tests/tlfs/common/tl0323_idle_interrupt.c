/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 7.5 wakes an idle VP for an interrupt, which is delivered when it is enabled.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0323)
{
    SETUP_SINT1();
    uint64_t deadline = timer_start(0, 1, 50 * MS);
    irq_on();
    while (!state->interrupts)
        rdmsr(MSR_GUEST_IDLE);
    irq_off();
    CHECK_GE(rdmsr(MSR_CLOCK), deadline);
    CHECK_EQ(state->interrupts, 1);
}

TLFS_PROGRAM_TEST(TL0323, .privileges = SYNIC_TIMERS | TLFS_ACCESS_GUEST_IDLE)

REGISTER_TLFS_TEST(TL0323, test, "Guest idle with IF set runs the interrupt handler",
                   TLFS_SPEC_V6_0B, "7.5");
