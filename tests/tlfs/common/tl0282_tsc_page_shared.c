/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.7 provides one reference TSC MSR for the partition, which starts at zero. */
#include "tlfs/program.h"

TLFS_GUEST(TL0282)
{
    CHECK_EQ(rdmsr(MSR_TSC_PAGE), 0);
    SYNC();
    if (vp == 0)
        wrmsr(MSR_TSC_PAGE, PAGE(0) | ENABLE);
    SYNC();
    CHECK_EQ(rdmsr(MSR_TSC_PAGE), PAGE(0) | ENABLE);
}

TLFS_PROGRAM_TEST(TL0282, .vps = 2, .privileges = TLFS_ACCESS_CLOCK | TLFS_ACCESS_TSC_PAGE)

REGISTER_TLFS_TEST(TL0282, test, "Reference TSC MSR starts at zero and is shared by all VPs",
                   TLFS_SPEC_V6_0B, "12.7");
