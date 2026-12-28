/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.5 expires a timer when the counter is equal to or greater than the count. */
#include "tlfs/program.h"

TLFS_GUEST(TL0444)
{
    enum { ROUNDS = 100 };
    SETUP_SINT1();
    for (unsigned i = 0; i < ROUNDS; ++i) {
        uint64_t count = rdmsr(MSR_CLOCK) - 1 + i % 3;
        wrmsr(MSR_TIMER_COUNT(0), count);
        wrmsr(MSR_TIMER_CONFIG(0), TIMER_SINT(1) | ENABLE);
        WAIT(message_type(SLOT(PAGE(0), 1)) == TIMER_MESSAGE);
        CHECK_EQ(MESSAGE_EXPIRATION(SLOT(PAGE(0), 1)), count);
        store32(SLOT(PAGE(0), 1), 0);
        wrmsr(MSR_EOM, 0);
        WAIT_EXPIRED(0);
    }
}

TLFS_PROGRAM_TEST(TL0444, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0444, test,
                   "Timer deadlines around the current count all expire",
                   TLFS_SPEC_V6_0B, "12.5");
