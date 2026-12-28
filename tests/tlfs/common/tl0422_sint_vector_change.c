/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.8 uses the vector of the SINT register when it generates the interrupt. */
#include "tlfs/program.h"

TLFS_GUEST(TL0422)
{
    SETUP_SINT1();
    timer_start(0, 1, 0);
    EXPECT_INTERRUPTS(1);
    store32(SLOT(PAGE(0), 1), 0);
    wrmsr(MSR_EOM, 0);
    wrmsr(MSR_SINT(1), VECTOR_B);
    timer_start(0, 1, 0);
    EXPECT_INTERRUPTS(2);
    CHECK_EQ(state->vectors[0], VECTOR_A);
    CHECK_EQ(state->vectors[1], VECTOR_B);
}

TLFS_PROGRAM_TEST(TL0422, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0422, test,
                   "Changing the SINT vector affects only later messages",
                   TLFS_SPEC_V6_0B, "11.8");
