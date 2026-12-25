/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 4.2.2 requires #GP for an access to this MSR without the privilege. */
#include "tlfs/program.h"

TLFS_GUEST(TL0122)
{
    uint64_t value;
    CHECK_GP(try_rdmsr(state, MSR_SCONTROL, &value));
    CHECK_GP(try_wrmsr(state, MSR_SCONTROL, 0));
    CHECK_GP(try_rdmsr(state, MSR_SVERSION, &value));
}

TLFS_PROGRAM_TEST(TL0122, .withheld = TLFS_ACCESS_SYNIC)

REGISTER_TLFS_TEST(TL0122, test, "SCONTROL and SVERSION access raises #GP without AccessSynicRegs",
                   TLFS_SPEC_V6_0B, "4.2.2");
