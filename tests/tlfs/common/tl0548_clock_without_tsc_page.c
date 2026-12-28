/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 4.2.2 defines a separate privilege for each group of MSRs. */
#include "tlfs/program.h"

TLFS_GUEST(TL0548)
{
    uint64_t value;
    CHECK_FAULT(try_rdmsr(state, MSR_CLOCK, &value), 0);
    CHECK_GP(try_rdmsr(state, MSR_TSC_PAGE, &value));
}

TLFS_PROGRAM_TEST(TL0548, .privileges = TLFS_ACCESS_CLOCK, .withheld = TLFS_ACCESS_TSC_PAGE)

REGISTER_TLFS_TEST(TL0548, test,
                   "Granting only the clock does not grant the TSC page",
                   TLFS_SPEC_V6_0B, "4.2.2");
