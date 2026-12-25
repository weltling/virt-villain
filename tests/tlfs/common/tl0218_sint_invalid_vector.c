/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.8 raises #GP for SINT vectors below 16. */
#include "tlfs/program.h"

TLFS_GUEST(TL0218)
{
    wrmsr(MSR_SINT(1), VECTOR_A);
    for (unsigned vector = 0; vector < 16; ++vector) {
        CHECK_GP(try_wrmsr(state, MSR_SINT(1), vector));
        CHECK_EQ(rdmsr(MSR_SINT(1)), VECTOR_A);
    }
}

TLFS_PROGRAM_TEST(TL0218, .privileges = TLFS_ACCESS_SYNIC)

REGISTER_TLFS_TEST(TL0218, test,
                   "Unmasked SINT rejects vectors 0 to 15 with #GP and keeps the old value",
                   TLFS_SPEC_V6_0B, "11.8");
