/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 4.2.2 defines a separate privilege for each group of MSRs. */
#include "tlfs/program.h"

TLFS_GUEST(TL0546)
{
    uint64_t value;
    CHECK_FAULT(try_rdmsr(state, MSR_SCONTROL, &value), 0);
    CHECK_FAULT(try_rdmsr(state, MSR_SIMP, &value), 0);
    CHECK_FAULT(try_rdmsr(state, MSR_SINT(3), &value), 0);
    CHECK_GP(try_rdmsr(state, MSR_TIMER_CONFIG(0), &value));
    CHECK_GP(try_rdmsr(state, MSR_TIMER_COUNT(3), &value));
}

TLFS_PROGRAM_TEST(TL0546, .privileges = TLFS_ACCESS_SYNIC, .withheld = TLFS_ACCESS_TIMER)

REGISTER_TLFS_TEST(TL0546, test,
                   "Granting only SynIC does not grant the timers",
                   TLFS_SPEC_V6_0B, "4.2.2");
