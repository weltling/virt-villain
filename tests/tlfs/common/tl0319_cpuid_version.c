/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 2.4 reports the version only after the guest OS ID was set. */
#include "tlfs/program.h"

TLFS_GUEST(TL0319)
{
    uint32_t regs[4];
    cpuid(0x40000002, regs);
    for (unsigned i = 0; i < 4; ++i)
        CHECK_EQ(regs[i], 0);
    wrmsr(MSR_GUEST_OS_ID, OS_ID);
    cpuid(0x40000002, regs);
    CHECK_NE(regs[0], 0);
    CHECK_NE(regs[1] >> 16, 0);
}

TLFS_PROGRAM_TEST(TL0319, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0319, test,
                   "Leaf 0x40000002 is zero before the guest OS ID is set and valid afterwards",
                   TLFS_SPEC_V6_0B, "2.4");
