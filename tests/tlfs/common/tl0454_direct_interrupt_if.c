/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.2 asserts an ordinary APIC interrupt when a direct timer expires. */
#include "tlfs/program.h"

TLFS_GUEST(TL0454)
{
    apic_enable();
    wrmsr(MSR_TIMER_COUNT(0), 1);
    wrmsr(MSR_TIMER_CONFIG(0), TIMER_DIRECT | TIMER_VECTOR(VECTOR_B) | ENABLE);
    WAIT(apic_pending(VECTOR_B));
    delay(QUIET);
    CHECK_EQ(state->interrupts, 0);
    EXPECT_INTERRUPTS(1);
}

TLFS_PROGRAM_TEST(TL0454, .privileges = SYNIC_TIMERS, .features = TLFS_FEATURE_DIRECT_TIMERS)

REGISTER_TLFS_TEST(TL0454, test,
                   "Direct timer interrupt stays pending while IF is clear",
                   TLFS_SPEC_V6_0B, "12.2");
