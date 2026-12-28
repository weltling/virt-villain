/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.8 delivers the next message after EOM, also when the handler writes it. */
#include "tlfs/program.h"

TLFS_HANDLER(TL0431)
{
    uint64_t slot = SLOT(PAGE(0), 1);
    if (message_type(slot) == TIMER_MESSAGE) {
        ++SHARED[0];
        store32(slot, 0);
        wrmsr(MSR_EOM, 0);
    }
}

TLFS_GUEST(TL0431)
{
    enum { MESSAGES = 200 };
    SETUP_SINT1();
    SET_HANDLER(TL0431);
    irq_on();
    for (uint64_t i = 0; i < MESSAGES; ++i) {
        /* Two timers compete for the slot. */
        timer_start(0, 1, 0);
        timer_start(1, 1, 0);
        WAIT(SHARED[0] == 2 * (i + 1));
    }
    irq_off();
}

TLFS_PROGRAM_TEST(TL0431, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0431, test,
                   "EOM writes from an interrupt handler lose no message",
                   TLFS_SPEC_V6_0B, "11.8");
