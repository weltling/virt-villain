/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.5 keeps a periodic timer enabled until it is explicitly disabled. */
#include "tlfs/program.h"

TLFS_GUEST(TL0464)
{
    SETUP_SINT1();
    wrmsr(MSR_TIMER_COUNT(0), MS);
    wrmsr(MSR_TIMER_CONFIG(0), TIMER_SINT(1) | TIMER_PERIODIC | ENABLE);
    WAIT(message_type(SLOT(PAGE(0), 1)) == TIMER_MESSAGE);
    /* The slot stays used, so further expirations stay pending. */
    for (unsigned i = 0; i < 1000; ++i)
        CHECK_EQ(rdmsr(MSR_TIMER_CONFIG(0)) & ENABLE, ENABLE);
    EXPECT_INTERRUPTS(1);
    CHECK_EQ(rdmsr(MSR_TIMER_CONFIG(0)) & ENABLE, ENABLE);
}

TLFS_PROGRAM_TEST(TL0464, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0464, test,
                   "Timer config read during a pending periodic expiration stays enabled",
                   TLFS_SPEC_V6_0B, "12.5");
