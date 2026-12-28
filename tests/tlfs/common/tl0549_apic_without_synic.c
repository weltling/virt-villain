/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 4.2.2 defines a separate privilege for each group of MSRs. */
#include "tlfs/program.h"

TLFS_GUEST(TL0549)
{
    uint64_t value;
    CHECK_FAULT(try_rdmsr(state, MSR_TPR, &value), 0);
    CHECK_FAULT(try_rdmsr(state, MSR_ASSIST, &value), 0);
    CHECK_GP(try_rdmsr(state, MSR_SCONTROL, &value));
    CHECK_GP(try_rdmsr(state, MSR_SIMP, &value));
    CHECK_GP(try_rdmsr(state, MSR_SINT(0), &value));
}

TLFS_PROGRAM_TEST(TL0549, .privileges = TLFS_ACCESS_APIC, .withheld = TLFS_ACCESS_SYNIC)

REGISTER_TLFS_TEST(TL0549, test,
                   "Granting only APIC MSRs does not grant SynIC",
                   TLFS_SPEC_V6_0B, "4.2.2");
