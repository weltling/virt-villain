/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.6 defines the vector, the enable bit and the target VP of this MSR. */
#include "tlfs/program.h"

TLFS_GUEST(TL0327)
{
    const uint64_t control = VECTOR_A | UINT64_C(1) << 16;
    wrmsr(MSR_REENLIGHTENMENT, control);
    CHECK_EQ(rdmsr(MSR_REENLIGHTENMENT), control);
    wrmsr(MSR_REENLIGHTENMENT, 0);
    CHECK_EQ(rdmsr(MSR_REENLIGHTENMENT), 0);
}

TLFS_PROGRAM_TEST(TL0327, .privileges = TLFS_ACCESS_REENLIGHTENMENT)

REGISTER_TLFS_TEST(TL0327, test,
                   "Reenlightenment control keeps the vector, enable bit and target VP",
                   TLFS_SPEC_V6_0B, "16.6");
