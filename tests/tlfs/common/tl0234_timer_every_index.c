/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.5 provides four timers that report their index. */
#include "tlfs/program.h"

TLFS_GUEST(TL0234)
{
    SETUP_SINT1();
    for (unsigned i = 1; i < 4; ++i) {
        uint64_t deadline = timer_start(i, 1, 2 * MS);
        EXPECT_INTERRUPTS(i);
        CHECK_EQ(MESSAGE_TIMER(SLOT(PAGE(0), 1)), i);
        CHECK_GE(MESSAGE_DELIVERY(SLOT(PAGE(0), 1)), deadline);
        store32(SLOT(PAGE(0), 1), 0);
        wrmsr(MSR_EOM, 0);
    }
}

TLFS_PROGRAM_TEST(TL0234, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0234, test, "Timers 1 to 3 expire with their own index and never early",
                   TLFS_SPEC_V6_0B, "12.5");
