/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 11.9 defines the SIM page as an array of 16 message slots, one for each SINT.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0207)
{
    synic_enable(PAGE(0));
    /* A timer cannot use SINT0. */
    for (unsigned sint = 1; sint < 16; ++sint) {
        wrmsr(MSR_SINT(sint), VECTOR_A + sint);
        timer_start(0, sint, 0);
        WAIT(message_type(SLOT(PAGE(0), sint)) == TIMER_MESSAGE);
        for (unsigned other = 0; other < 16; ++other)
            if (other != sint)
                CHECK_EQ(message_type(SLOT(PAGE(0), other)), 0);
        EXPECT_INTERRUPTS(sint);
        CHECK_EQ(state->vectors[sint - 1], VECTOR_A + sint);
        store32(SLOT(PAGE(0), sint), 0);
        wrmsr(MSR_EOM, 0);
    }
}

TLFS_PROGRAM_TEST(TL0207, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0207, test,
                   "SINT1 to SINT15 each deliver into their own slot and leave the others empty",
                   TLFS_SPEC_V6_0B, "11.9");
