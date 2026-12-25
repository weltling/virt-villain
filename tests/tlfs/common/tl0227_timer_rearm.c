/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.5 starts a timer again when AutoEnable is set and the count is written. */
#include "tlfs/program.h"

TLFS_GUEST(TL0227)
{
    SETUP_SINT1();
    wrmsr(MSR_TIMER_CONFIG(0), TIMER_SINT(1) | TIMER_AUTO);
    for (unsigned i = 1; i <= 3; ++i) {
        uint64_t deadline = rdmsr(MSR_CLOCK) + 2 * MS;
        wrmsr(MSR_TIMER_COUNT(0), deadline);
        EXPECT_INTERRUPTS(i);
        CHECK_GE(rdmsr(MSR_CLOCK), deadline);
        CHECK_EQ(rdmsr(MSR_TIMER_CONFIG(0)) & ENABLE, 0);
        store32(SLOT(PAGE(0), 1), 0);
        wrmsr(MSR_EOM, 0);
    }
}

TLFS_PROGRAM_TEST(TL0227, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0227, test,
                   "Expired one shot timer fires again after a new count with AutoEnable",
                   TLFS_SPEC_V6_0B, "12.5");
