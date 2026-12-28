/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 4.2.2 defines a separate privilege for each group of MSRs. */
#include "tlfs/program.h"

TLFS_GUEST(TL0547)
{
    uint64_t value;
    CHECK_FAULT(try_rdmsr(state, MSR_TIMER_CONFIG(0), &value), 0);
    CHECK_FAULT(try_rdmsr(state, MSR_TIMER_COUNT(3), &value), 0);
    CHECK_GP(try_rdmsr(state, MSR_CLOCK, &value));
}

TLFS_PROGRAM_TEST(TL0547, .privileges = TLFS_ACCESS_SYNIC | TLFS_ACCESS_TIMER,
                  .withheld = TLFS_ACCESS_CLOCK)

REGISTER_TLFS_TEST(TL0547, test,
                   "Granting only the timers does not grant the clock",
                   TLFS_SPEC_V6_0B, "4.2.2");
