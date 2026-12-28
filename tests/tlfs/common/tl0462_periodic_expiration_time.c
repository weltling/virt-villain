/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 13.3 reports the expected expiration time of a periodic timer. */
#include "tlfs/program.h"

TLFS_GUEST(TL0462)
{
    enum { PERIOD = 5 };
    SETUP_SINT1();
    uint64_t start = rdmsr(MSR_CLOCK), previous = 0;
    wrmsr(MSR_TIMER_COUNT(0), PERIOD * MS);
    wrmsr(MSR_TIMER_CONFIG(0), TIMER_SINT(1) | TIMER_PERIODIC | ENABLE);
    for (unsigned i = 0; i < 5; ++i) {
        WAIT(message_type(SLOT(PAGE(0), 1)) == TIMER_MESSAGE);
        uint64_t expiration = MESSAGE_EXPIRATION(SLOT(PAGE(0), 1));
        CHECK_GE(expiration, start + PERIOD * MS);
        CHECK_LE(expiration, MESSAGE_DELIVERY(SLOT(PAGE(0), 1)));
        if (previous) {
            CHECK_GT(expiration, previous);
            CHECK_EQ((expiration - previous) % (PERIOD * MS), 0);
        }
        previous = expiration;
        store32(SLOT(PAGE(0), 1), 0);
        wrmsr(MSR_EOM, 0);
    }
}

TLFS_PROGRAM_TEST(TL0462, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0462, test,
                   "Expiration time of a periodic message advances by whole periods",
                   TLFS_SPEC_V6_0B, "13.3");
