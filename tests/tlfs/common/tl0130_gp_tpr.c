/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 4.2.2 requires #GP for an access to this MSR without the privilege. */
#include "tlfs/program.h"

TLFS_GUEST(TL0130)
{
    uint64_t value;
    CHECK_GP(try_rdmsr(state, MSR_TPR, &value));
    CHECK_GP(try_wrmsr(state, MSR_TPR, 0));
}

TLFS_PROGRAM_TEST(TL0130, .withheld = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL0130, test, "TPR MSR read and write raise #GP without AccessIntrCtrlRegs",
                   TLFS_SPEC_V6_0B, "4.2.2");
