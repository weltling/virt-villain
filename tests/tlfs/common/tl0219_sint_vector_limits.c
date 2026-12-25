/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.8 allows SINT vectors from 16 to 255. */
#include "tlfs/program.h"

TLFS_GUEST(TL0219)
{
    wrmsr(MSR_SINT(1), 16);
    CHECK_EQ(rdmsr(MSR_SINT(1)), 16);
    wrmsr(MSR_SINT(1), 255);
    CHECK_EQ(rdmsr(MSR_SINT(1)), 255);
}

TLFS_PROGRAM_TEST(TL0219, .privileges = TLFS_ACCESS_SYNIC)

REGISTER_TLFS_TEST(TL0219, test, "SINT accepts vectors 16 and 255",
                   TLFS_SPEC_V6_0B, "11.8");
