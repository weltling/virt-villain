/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.4 gives each SINT its own vector field, which may repeat. */
#include "tlfs/program.h"

TLFS_GUEST(TL0217)
{
    SETUP_SINT1();
    wrmsr(MSR_SINT(2), VECTOR_A);
    timer_start(0, 1, 0);
    timer_start(1, 2, 0);
    WAIT(message_type(SLOT(PAGE(0), 1)) == TIMER_MESSAGE);
    WAIT(message_type(SLOT(PAGE(0), 2)) == TIMER_MESSAGE);
    /* Interrupts of one vector can merge while they are pending. */
    irq_on();
    WAIT(state->interrupts);
    irq_off();
}

TLFS_PROGRAM_TEST(TL0217, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0217, test,
                   "Two SINTs with one vector fill both slots and raise the interrupt",
                   TLFS_SPEC_V6_0B, "11.4");
