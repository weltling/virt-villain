/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.5 signals each timer once for each time that it is armed. */
#include "tlfs/program.h"

TLFS_GUEST(TL0573)
{
    enum { ROUNDS = 200 };
    uint64_t sim = PAGE(vp), deadline;
    synic_enable(sim);
    for (unsigned i = 0; i < 4; ++i)
        wrmsr(MSR_SINT(1 + i), VECTOR_A + i);
    SYNC();
    for (unsigned round = 1; round <= ROUNDS; ++round) {
        for (unsigned i = 0; i < 4; ++i)
            state->dump[i] = timer_start(i, 1 + i, 100 * i);
        for (unsigned i = 0; i < 4; ++i) {
            WAIT(message_type(SLOT(sim, 1 + i)) == TIMER_MESSAGE);
            deadline = MESSAGE_EXPIRATION(SLOT(sim, 1 + i));
            CHECK_EQ(MESSAGE_TIMER(SLOT(sim, 1 + i)), i);
            CHECK_EQ(deadline, state->dump[i]);
            store32(SLOT(sim, 1 + i), 0);
        }
        EXPECT_INTERRUPTS(4 * round);
        wrmsr(MSR_EOM, 0);
    }
    SYNC();
}

TLFS_PROGRAM_TEST(TL0573, .vps = 2, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0573, test,
                   "Both VPs rearm all four timers in a loop without losses",
                   TLFS_SPEC_V6_0B, "12.5");
