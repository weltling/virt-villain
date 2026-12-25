/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.13 describes how a guest detects the hypervisor and its interface. */
#include "tlfs/program.h"

TLFS_GUEST(TL0315)
{
    uint32_t regs[4];
    cpuid(1, regs);
    CHECK_EQ(regs[2] >> 31, 1);
    cpuid(0x40000000, regs);
    CHECK_GE(regs[0], 0x40000005);
    cpuid(TLFS_HV_CPUID_INTERFACE, regs);
    CHECK_EQ(regs[0], TLFS_HV_INTERFACE);
}

TLFS_PROGRAM_TEST(TL0315)

REGISTER_TLFS_TEST(TL0315, test, "CPUID reports the hypervisor, Hv#1 and enough leaves",
                   TLFS_SPEC_V6_0B, "3.13");
