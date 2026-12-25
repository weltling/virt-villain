/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 4.2.2 requires #GP for an access to this MSR without the privilege. */
#include "tlfs/program.h"

TLFS_GUEST(TL0128)
{
    CHECK_GP(try_wrmsr(state, MSR_EOI, 0));
}

TLFS_PROGRAM_TEST(TL0128, .withheld = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL0128, test, "EOI MSR write raises #GP without AccessIntrCtrlRegs",
                   TLFS_SPEC_V6_0B, "4.2.2");
