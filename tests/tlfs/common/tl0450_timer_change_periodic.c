/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.5 allows changes to a timer while it is disabled. */
#include "tlfs/program.h"

TLFS_GUEST(TL0450)
{
    SETUP_SINT1();
    timer_start(0, 1, 0);
    WAIT(message_type(SLOT(PAGE(0), 1)) == TIMER_MESSAGE);
    store32(SLOT(PAGE(0), 1), 0);
    wrmsr(MSR_EOM, 0);
    WAIT_EXPIRED(0);
    uint64_t start = rdmsr(MSR_CLOCK);
    wrmsr(MSR_TIMER_COUNT(0), 2 * MS);
    wrmsr(MSR_TIMER_CONFIG(0), TIMER_SINT(1) | TIMER_PERIODIC | ENABLE);
    for (unsigned i = 1; i <= 3; ++i) {
        WAIT(message_type(SLOT(PAGE(0), 1)) == TIMER_MESSAGE);
        CHECK_GE(MESSAGE_DELIVERY(SLOT(PAGE(0), 1)), start + i * 2 * MS);
        store32(SLOT(PAGE(0), 1), 0);
        wrmsr(MSR_EOM, 0);
    }
    CHECK_EQ(rdmsr(MSR_TIMER_CONFIG(0)) & ENABLE, ENABLE);
}

TLFS_PROGRAM_TEST(TL0450, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0450, test,
                   "Timer switched from one shot to periodic while disabled works",
                   TLFS_SPEC_V6_0B, "12.5");
