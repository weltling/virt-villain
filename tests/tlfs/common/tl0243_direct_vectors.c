/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.2 controls the vector of a direct timer with its ApicVector field. */
#include "tlfs/program.h"

TLFS_GUEST(TL0243)
{
    uint32_t seen = 0;
    apic_enable();
    for (unsigned i = 0; i < 4; ++i) {
        wrmsr(MSR_TIMER_COUNT(i), 1);
        wrmsr(MSR_TIMER_CONFIG(i), TIMER_DIRECT | TIMER_VECTOR(VECTOR_A + i) | ENABLE);
    }
    EXPECT_INTERRUPTS(4);
    for (unsigned i = 0; i < 4; ++i)
        seen |= 1U << (state->vectors[i] - VECTOR_A);
    CHECK_EQ(seen, 0xf);
}

TLFS_PROGRAM_TEST(TL0243, .privileges = SYNIC_TIMERS, .features = TLFS_FEATURE_DIRECT_TIMERS)

REGISTER_TLFS_TEST(TL0243, test, "Four direct timers raise four different vectors",
                   TLFS_SPEC_V6_0B, "12.2");
