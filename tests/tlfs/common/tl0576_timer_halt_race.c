/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.1 signals a timer also when the VP enters HLT at that time. */
#include "tlfs/program.h"

TLFS_GUEST(TL0576)
{
    enum { ROUNDS = 2000 };
    synic_enable(PAGE(vp));
    wrmsr(MSR_SINT(1), VECTOR_A);
    SYNC();
    for (uint32_t i = 1; i <= ROUNDS; ++i) {
        /* The deadline passes before, during and after the entry to HLT. */
        timer_start(0, 1, i % 100);
        while (state->interrupts < i)
            halt();
        CHECK_EQ(message_type(SLOT(PAGE(vp), 1)), TIMER_MESSAGE);
        store32(SLOT(PAGE(vp), 1), 0);
        wrmsr(MSR_EOM, 0);
    }
    SYNC();
}

TLFS_PROGRAM_TEST(TL0576, .vps = 2, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0576, test,
                   "Timer expiry during HLT entry is never lost",
                   TLFS_SPEC_V6_0B, "12.1");
