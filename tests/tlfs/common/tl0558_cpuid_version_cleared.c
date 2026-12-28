/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 2.4 fills the version leaf once the guest OS ID has been set. */
#include "tlfs/program.h"

TLFS_GUEST(TL0558)
{
    uint32_t before[4], after[4];
    wrmsr(MSR_GUEST_OS_ID, OS_ID);
    cpuid(0x40000002, before);
    CHECK_NE(before[0], 0);
    wrmsr(MSR_GUEST_OS_ID, 0);
    cpuid(0x40000002, after);
    for (unsigned i = 0; i < 4; ++i)
        CHECK_EQ(after[i], before[i]);
}

TLFS_PROGRAM_TEST(TL0558, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0558, test,
                   "Version leaf keeps its contents when the guest OS ID is cleared",
                   TLFS_SPEC_V6_0B, "2.4");
