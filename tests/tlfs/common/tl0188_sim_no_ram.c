/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.9 implements the SIM page as an overlay, which needs no RAM below it. */
#include "tlfs/program.h"

TLFS_GUEST(TL0188)
{
    apic_enable();
    CHECK_FAULT(try_wrmsr(state, MSR_SIMP, NO_RAM(0) | ENABLE), 0);
    wrmsr(MSR_SCONTROL, ENABLE);
    wrmsr(MSR_SINT(1), VECTOR_A);
    timer_start(0, 1, 0);
    WAIT(message_type(SLOT(NO_RAM(0), 1)) == TIMER_MESSAGE);
    EXPECT_INTERRUPTS(1);
}

TLFS_PROGRAM_TEST(TL0188, .privileges = SYNIC_TIMERS, .synic_overlay = true)

REGISTER_TLFS_TEST(TL0188, test, "SIM page works at a GPA without RAM and receives a timer message",
                   TLFS_SPEC_V6_0B, "11.9");
