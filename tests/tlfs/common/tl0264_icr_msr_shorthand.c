/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 10.2.3 maps the low half of this MSR to the APIC ICR low register with its
 * shorthand.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0264)
{
    apic_enable();
    SYNC();
    if (vp == 0)
        wrmsr(MSR_ICR, 0xc4000 | VECTOR_A);
    else
        EXPECT_INTERRUPTS(1);
    SYNC();
    EXPECT_QUIET();
    CHECK_EQ(state->interrupts, vp);
}

TLFS_PROGRAM_TEST(TL0264, .vps = 2, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL0264, test, "ICR MSR shorthand reaches every VP except the sender",
                   TLFS_SPEC_V6_0B, "10.2.3");
