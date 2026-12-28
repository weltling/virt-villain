/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.4 treats a slot with any nonzero message type as used. */
#include "tlfs/program.h"

TLFS_GUEST(TL0435)
{
    SETUP_SINT1();
    store32(SLOT(PAGE(0), 1), 1);
    timer_start(0, 1, 0);
    EXPECT_QUIET();
    CHECK_EQ(message_type(SLOT(PAGE(0), 1)), 1);
    /* Another used value must not start a delivery either. */
    store32(SLOT(PAGE(0), 1), 2);
    wrmsr(MSR_EOM, 0);
    EXPECT_QUIET();
    CHECK_EQ(message_type(SLOT(PAGE(0), 1)), 2);
}

TLFS_PROGRAM_TEST(TL0435, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0435, test,
                   "Slot write of a new type by the guest does not trigger delivery",
                   TLFS_SPEC_V6_0B, "11.4");
