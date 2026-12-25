/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.1 may defer a lazy timer but never signals it before its expiration time. */
#include "tlfs/program.h"

TLFS_GUEST(TL0233)
{
    SETUP_SINT1();
    uint64_t deadline = rdmsr(MSR_CLOCK) + 5 * MS;
    wrmsr(MSR_TIMER_COUNT(0), deadline);
    wrmsr(MSR_TIMER_CONFIG(0), TIMER_SINT(1) | TIMER_LAZY | ENABLE);
    EXPECT_INTERRUPTS(1);
    CHECK_GE(MESSAGE_DELIVERY(SLOT(PAGE(0), 1)), deadline);
    store32(SLOT(PAGE(0), 1), 0);
    wrmsr(MSR_EOM, 0);
    uint64_t start = rdmsr(MSR_CLOCK);
    wrmsr(MSR_TIMER_COUNT(1), 5 * MS);
    wrmsr(MSR_TIMER_CONFIG(1), TIMER_SINT(1) | TIMER_LAZY | TIMER_PERIODIC | ENABLE);
    WAIT(message_type(SLOT(PAGE(0), 1)) == TIMER_MESSAGE);
    CHECK_GE(MESSAGE_DELIVERY(SLOT(PAGE(0), 1)), start + 5 * MS);
}

TLFS_PROGRAM_TEST(TL0233, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0233, test, "Lazy timer never expires early in one shot and periodic mode",
                   TLFS_SPEC_V6_0B, "12.1");
