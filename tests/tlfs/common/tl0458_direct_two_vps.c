/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.2 asserts an ordinary APIC interrupt when a direct timer expires. */
#include "tlfs/program.h"

TLFS_GUEST(TL0458)
{
    apic_enable();
    SYNC();
    for (uint32_t i = 1; i <= 50; ++i) {
        wrmsr(MSR_TIMER_COUNT(0), rdmsr(MSR_CLOCK) + MS / 10);
        wrmsr(MSR_TIMER_CONFIG(0), TIMER_DIRECT | TIMER_VECTOR(VECTOR_A + vp) | ENABLE);
        EXPECT_INTERRUPTS(i);
        CHECK_EQ(state->vectors[(i - 1) % TLFS_STATE_VECTORS], VECTOR_A + vp);
    }
    SYNC();
}

TLFS_PROGRAM_TEST(TL0458, .vps = 2, .privileges = SYNIC_TIMERS,
                  .features = TLFS_FEATURE_DIRECT_TIMERS)

REGISTER_TLFS_TEST(TL0458, test,
                   "Direct timers on both VPs stay separate",
                   TLFS_SPEC_V6_0B, "12.2");
