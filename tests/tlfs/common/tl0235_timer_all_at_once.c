/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.1 provides four independent timers for each VP. */
#include "tlfs/program.h"

TLFS_GUEST(TL0235)
{
    uint64_t deadline[4];
    synic_enable(PAGE(0));
    for (unsigned i = 0; i < 4; ++i)
        wrmsr(MSR_SINT(i + 1), VECTOR_A + i);
    for (unsigned i = 0; i < 4; ++i)
        deadline[i] = timer_start(i, i + 1, (4 - i) * MS);
    EXPECT_INTERRUPTS(4);
    for (unsigned i = 0; i < 4; ++i) {
        CHECK_EQ(MESSAGE_TIMER(SLOT(PAGE(0), i + 1)), i);
        CHECK_GE(MESSAGE_DELIVERY(SLOT(PAGE(0), i + 1)), deadline[i]);
    }
}

TLFS_PROGRAM_TEST(TL0235, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0235, test, "All four timers run at once on four SINTs",
                   TLFS_SPEC_V6_0B, "12.1");
