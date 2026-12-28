/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.9 reserves SINT0 for messages of the hypervisor, which timers cannot use. */
#include "tlfs/program.h"

TLFS_GUEST(TL0421)
{
    synic_enable(PAGE(0));
    for (unsigned sint = 0; sint < 16; ++sint)
        wrmsr(MSR_SINT(sint), VECTOR_A + sint);
    for (unsigned i = 0; i < 4; ++i)
        timer_start(i, i + 1, 0);
    EXPECT_INTERRUPTS(4);
    for (unsigned i = 0; i < 256; i += 8)
        CHECK_EQ(load(SLOT(PAGE(0), 0) + i), 0);
}

TLFS_PROGRAM_TEST(TL0421, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0421, test,
                   "SINT0 slot stays unused by timer messages",
                   TLFS_SPEC_V6_0B, "11.9");
