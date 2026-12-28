/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 12.1 defines a partition wide reference counter with a constant rate of 100
 * ns units.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0514)
{
    for (unsigned i = 0; i < 1000; ++i) {
        uint64_t before = rdmsr(MSR_CLOCK);
        /* Far longer than 100 ns on every processor. */
        delay(10000);
        CHECK_GT(rdmsr(MSR_CLOCK), before);
    }
}

TLFS_PROGRAM_TEST(TL0514, .privileges = TLFS_ACCESS_CLOCK)

REGISTER_TLFS_TEST(TL0514, test,
                   "Reference counter advances during a short pause",
                   TLFS_SPEC_V6_0B, "12.1");
