/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.5 defines the expiration by the reference counter for each timer. */
#include "tlfs/program.h"

TLFS_GUEST(TL0443)
{
    synic_enable(PAGE(0));
    for (unsigned i = 0; i < 4; ++i)
        wrmsr(MSR_SINT(i + 1), VECTOR_A + i);
    uint64_t deadline = rdmsr(MSR_CLOCK) + 5 * MS;
    for (unsigned i = 0; i < 4; ++i) {
        wrmsr(MSR_TIMER_COUNT(i), deadline + i);
        wrmsr(MSR_TIMER_CONFIG(i), TIMER_SINT(i + 1) | ENABLE);
    }
    EXPECT_INTERRUPTS(4);
    for (unsigned i = 0; i < 4; ++i) {
        CHECK_EQ(MESSAGE_EXPIRATION(SLOT(PAGE(0), i + 1)), deadline + i);
        CHECK_GE(MESSAGE_DELIVERY(SLOT(PAGE(0), i + 1)), deadline + i);
    }
}

TLFS_PROGRAM_TEST(TL0443, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0443, test,
                   "One shot timers one unit apart all expire",
                   TLFS_SPEC_V6_0B, "12.5");
