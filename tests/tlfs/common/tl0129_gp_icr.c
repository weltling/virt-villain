/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 4.2.2 requires #GP for an access to this MSR without the privilege. */
#include "tlfs/program.h"

TLFS_GUEST(TL0129)
{
    uint64_t value;
    CHECK_GP(try_rdmsr(state, MSR_ICR, &value));
    CHECK_GP(try_wrmsr(state, MSR_ICR, 0x44000 | VECTOR_A));
    CHECK_EQ(apic_pending(VECTOR_A), 0);
}

TLFS_PROGRAM_TEST(TL0129, .withheld = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL0129, test, "ICR MSR read and write raise #GP without AccessIntrCtrlRegs",
                   TLFS_SPEC_V6_0B, "4.2.2");
