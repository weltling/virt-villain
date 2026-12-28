/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.5 uses the count that is in the register when the timer runs. */
#include "tlfs/program.h"

TLFS_GUEST(TL0447)
{
    SETUP_SINT1();
    wrmsr(MSR_TIMER_COUNT(0), rdmsr(MSR_CLOCK) + 10000 * MS);
    uint64_t deadline = rdmsr(MSR_CLOCK) + 5 * MS;
    wrmsr(MSR_TIMER_COUNT(0), deadline);
    wrmsr(MSR_TIMER_CONFIG(0), TIMER_SINT(1) | ENABLE);
    EXPECT_INTERRUPTS(1);
    CHECK_EQ(MESSAGE_EXPIRATION(SLOT(PAGE(0), 1)), deadline);
}

TLFS_PROGRAM_TEST(TL0447, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0447, test,
                   "Count written twice uses the last value",
                   TLFS_SPEC_V6_0B, "12.5");
