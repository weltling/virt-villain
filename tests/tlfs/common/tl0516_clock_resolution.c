/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 12.1 defines a partition wide reference counter with a constant rate of 100
 * ns units.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0516)
{
    uint32_t digits = 0;
    /* A coarser clock would leave gaps in the last decimal digit. */
    WAIT((digits |= 1U << rdmsr(MSR_CLOCK) % 10) == 0x3ff);
}

TLFS_PROGRAM_TEST(TL0516, .privileges = TLFS_ACCESS_CLOCK)

REGISTER_TLFS_TEST(TL0516, test,
                   "Reference counter resolution is one unit",
                   TLFS_SPEC_V6_0B, "12.1");
