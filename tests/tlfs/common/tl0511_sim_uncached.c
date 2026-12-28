/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.2 leaves the choice of the mapping attributes to the guest. */
#include "tlfs/program.h"

TLFS_GUEST(TL0511)
{
    /* PWT and PCD select an uncached mapping. */
    map(0, PAGE(0) | PTE_RW | 0x18);
    SETUP_SINT1();
    for (uint32_t i = 1; i <= 20; ++i) {
        uint64_t deadline = timer_start(0, 1, 0);
        EXPECT_INTERRUPTS(i);
        CHECK_EQ(message_type(SLOT(WINDOW(0), 1)), TIMER_MESSAGE);
        CHECK_EQ(MESSAGE_EXPIRATION(SLOT(WINDOW(0), 1)), deadline);
        store32(SLOT(WINDOW(0), 1), 0);
        wrmsr(MSR_EOM, 0);
    }
}

TLFS_PROGRAM_TEST(TL0511, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0511, test,
                   "SIM page is reached through an uncached mapping",
                   TLFS_SPEC_V6_0B, "9.2");
