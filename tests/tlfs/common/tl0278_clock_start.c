/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 12.4 initializes the reference counter to zero when the partition is created.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0278)
{
    /* The guest starts well within ten seconds of the creation of its partition. */
    CHECK_LT(rdmsr(MSR_CLOCK), 10000 * MS);
}

TLFS_PROGRAM_TEST(TL0278, .privileges = TLFS_ACCESS_CLOCK)

REGISTER_TLFS_TEST(TL0278, test, "Reference counter starts near zero in a new partition",
                   TLFS_SPEC_V6_0B, "12.4");
