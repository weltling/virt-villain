/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 4.2.2 requires #GP for an access to this MSR without the privilege. */
#include "tlfs/program.h"

TLFS_GUEST(TL0125)
{
    uint64_t value;
    for (unsigned i = 0; i < 16; ++i) {
        CHECK_GP(try_rdmsr(state, MSR_SINT(i), &value));
        CHECK_GP(try_wrmsr(state, MSR_SINT(i), SINT_MASKED));
    }
}

TLFS_PROGRAM_TEST(TL0125, .withheld = TLFS_ACCESS_SYNIC)

REGISTER_TLFS_TEST(TL0125, test, "SINT0 to SINT15 access raises #GP without AccessSynicRegs",
                   TLFS_SPEC_V6_0B, "4.2.2");
