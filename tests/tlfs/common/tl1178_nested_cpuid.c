/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.4 reports the enlightened VMCS versions in CPUID leaf 0x4000000A. */
#include "tlfs/program.h"

TLFS_GUEST(TL1178)
{
    enum { ENLIGHTENED_VMCS = 1 << 14 };
    uint32_t regs[4];
    cpuid(0x40000004, regs);
    CHECK_EQ(regs[0] & ENLIGHTENED_VMCS, ENLIGHTENED_VMCS);
    cpuid(0x40000000, regs);
    CHECK_GE(regs[0], 0x4000000a);
    cpuid(0x4000000a, regs);
    /* Version 1 lies between the lowest and the highest version. */
    CHECK_LE(regs[0] & 0xff, 1);
    CHECK_GE(regs[0] >> 8 & 0xff, 1);
}

TLFS_PROGRAM_TEST(TL1178, .nested = true)

REGISTER_TLFS_TEST(TL1178, test,
                   "Recommendation bit and version range in CPUID agree",
                   TLFS_SPEC_V6_0B, "16.4");
