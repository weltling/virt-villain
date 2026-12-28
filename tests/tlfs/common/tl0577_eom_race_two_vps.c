/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.4 keeps a message that arrives while the guest writes EOM. */
#include "tlfs/program.h"

TLFS_GUEST(TL0577)
{
    enum { ROUNDS = 1000 };
    uint64_t slot = SLOT(PAGE(vp), 1);
    synic_enable(PAGE(vp));
    wrmsr(MSR_SINT(1), VECTOR_A);
    SYNC();
    for (unsigned i = 0; i < ROUNDS; ++i) {
        uint32_t seen = 0;
        timer_start(0, 1, 0);
        timer_start(1, 1, i % 100);
        for (unsigned j = 0; j < 2; ++j) {
            WAIT(message_type(slot) == TIMER_MESSAGE);
            seen |= 1U << (MESSAGE_TIMER(slot) & 3);
            store32(slot, 0);
            wrmsr(MSR_EOM, 0);
        }
        CHECK_EQ(seen, 3);
    }
    SYNC();
}

TLFS_PROGRAM_TEST(TL0577, .vps = 2, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0577, test,
                   "Message arrival during EOM on both VPs is never lost",
                   TLFS_SPEC_V6_0B, "11.4");
