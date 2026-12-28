/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 8.11 defines the hypervisor leaves without any subleaf. */
#include "tlfs/program.h"

TLFS_GUEST(TL0553)
{
    uint32_t regs[4], other[4];
    for (uint32_t leaf = 0x40000000; leaf <= 0x40000006; ++leaf) {
        cpuid(leaf, regs);
        for (uint32_t subleaf = 1; subleaf; subleaf <<= 1) {
            __asm__ volatile ("cpuid" : "=a"(other[0]), "=b"(other[1]), "=c"(other[2]),
                              "=d"(other[3]) : "a"(leaf), "c"(subleaf));
            for (unsigned i = 0; i < 4; ++i)
                CHECK_EQ(other[i], regs[i]);
        }
    }
}

TLFS_PROGRAM_TEST(TL0553)

REGISTER_TLFS_TEST(TL0553, test,
                   "CPUID ignores the subleaf for hypervisor leaves",
                   TLFS_SPEC_V6_0B, "8.11");
