/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 4.2.2 requires #GP for an access to this MSR without the privilege. */
#include "tlfs/program.h"

TLFS_GUEST(TL0120)
{
    uint64_t value;
    CHECK_GP(try_rdmsr(state, MSR_CLOCK, &value));
}

TLFS_PROGRAM_TEST(TL0120, .withheld = TLFS_ACCESS_CLOCK)

REGISTER_TLFS_TEST(TL0120, test, "Reference counter read raises #GP without its privilege",
                   TLFS_SPEC_V6_0B, "4.2.2");
