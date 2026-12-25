/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.8 scans only the message queues of the VP that writes EOM. */
#include "tlfs/program.h"

TLFS_GUEST(TL0212)
{
    uint64_t slot = SLOT(PAGE(vp), 1);
    synic_enable(PAGE(vp));
    wrmsr(MSR_SINT(1), VECTOR_A);
    timer_start(0, 1, 0);
    WAIT(message_type(slot) == TIMER_MESSAGE);
    timer_start(1, 1, 0);
    delay(QUIET);
    SYNC();
    if (vp == 1) {
        store32(slot, 0);
        wrmsr(MSR_EOM, 0);
        WAIT(message_type(slot) == TIMER_MESSAGE);
        CHECK_EQ(MESSAGE_TIMER(slot), 1);
    }
    SYNC();
    if (vp == 0)
        CHECK_EQ(MESSAGE_TIMER(slot), 0);
}

TLFS_PROGRAM_TEST(TL0212, .vps = 2, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0212, test, "EOM on VP1 drains only the queue of VP1",
                   TLFS_SPEC_V6_0B, "11.8");
