/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.4 maintains the message queues of each VP separately. */
#include "tlfs/program.h"

TLFS_GUEST(TL0437)
{
    enum { ROUNDS = 200 };
    uint64_t slot = SLOT(PAGE(vp), 1);
    synic_enable(PAGE(vp));
    wrmsr(MSR_SINT(1), VECTOR_A);
    SYNC();
    for (unsigned round = 0; round < ROUNDS; ++round) {
        uint32_t seen = 0;
        for (unsigned i = 0; i < 4; ++i)
            timer_start(i, 1, 0);
        for (unsigned i = 0; i < 4; ++i) {
            WAIT(message_type(slot) == TIMER_MESSAGE);
            seen |= 1U << (MESSAGE_TIMER(slot) & 3);
            store32(slot, 0);
            wrmsr(MSR_EOM, 0);
        }
        CHECK_EQ(seen, 0xf);
    }
    SYNC();
}

TLFS_PROGRAM_TEST(TL0437, .vps = 2, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0437, test,
                   "Both VPs drain their queues at the same time",
                   TLFS_SPEC_V6_0B, "11.4");
