/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.4 queues each message until the guest has emptied the slot. */
#include "tlfs/program.h"

TLFS_GUEST(TL0433)
{
    enum { ROUNDS = 250 };
    uint32_t count[4] = {0, 0, 0, 0};
    SETUP_SINT1();
    for (unsigned round = 0; round < ROUNDS; ++round) {
        for (unsigned i = 0; i < 4; ++i)
            timer_start(i, 1, 0);
        for (unsigned i = 0; i < 4; ++i) {
            WAIT(message_type(SLOT(PAGE(0), 1)) == TIMER_MESSAGE);
            uint32_t timer = MESSAGE_TIMER(SLOT(PAGE(0), 1));
            CHECK_LT(timer, 4);
            ++count[timer & 3];
            store32(SLOT(PAGE(0), 1), 0);
            wrmsr(MSR_EOM, 0);
        }
    }
    for (unsigned i = 0; i < 4; ++i)
        CHECK_EQ(count[i], ROUNDS);
}

TLFS_PROGRAM_TEST(TL0433, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0433, test,
                   "One thousand queued and drained messages arrive in full",
                   TLFS_SPEC_V6_0B, "11.4");
