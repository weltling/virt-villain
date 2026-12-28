/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.8 latches an edge triggered interrupt, which masking does not withdraw. */
#include "tlfs/program.h"

TLFS_GUEST(TL0423)
{
    SETUP_SINT1();
    timer_start(0, 1, 0);
    WAIT(apic_pending(VECTOR_A));
    wrmsr(MSR_SINT(1), SINT_MASKED | VECTOR_A);
    EXPECT_INTERRUPTS(1);
    CHECK_EQ(state->vectors[0], VECTOR_A);
}

TLFS_PROGRAM_TEST(TL0423, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0423, test,
                   "Masking a SINT keeps an interrupt that is already pending",
                   TLFS_SPEC_V6_0B, "11.8");
