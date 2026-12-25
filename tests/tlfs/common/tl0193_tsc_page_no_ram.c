/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 12.7 overlays the reference TSC page on the GPA space, which needs no RAM
 * below it.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0193)
{
    CHECK_FAULT(try_wrmsr(state, MSR_TSC_PAGE, NO_RAM(0) | ENABLE), 0);
    if (!load32(NO_RAM(0)))
        UNSUPPORTED();
    uint64_t before = rdmsr(MSR_CLOCK);
    CHECK_GE(reference_time(NO_RAM(0)) + 1, before);
}

TLFS_PROGRAM_TEST(TL0193, .privileges = TLFS_ACCESS_CLOCK | TLFS_ACCESS_TSC_PAGE)

REGISTER_TLFS_TEST(TL0193, test, "Reference TSC page works at a GPA without RAM",
                   TLFS_SPEC_V6_0B, "12.7");
