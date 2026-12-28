/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 8.11 defines the hypervisor leaves, which do not depend on the mode of the
 * caller.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0551)
{
    uint32_t regs[4];
    for (uint32_t leaf = 0x40000000; leaf <= 0x40000006; ++leaf) {
        cpuid(leaf, regs);
        store(PAGE(0), leaf);
        CHECK_EQ(TRY_USER(state,
                          "mov %%rax, %%r8; mov (%%r8), %%eax; xor %%ecx, %%ecx; cpuid;"
                          "mov %%eax, (%%r8); mov %%ebx, 4(%%r8);"
                          "mov %%ecx, 8(%%r8); mov %%edx, 12(%%r8)", PAGE(0)), 0);
        for (unsigned i = 0; i < 4; ++i)
            CHECK_EQ(load32(PAGE(0) + 4 * i), regs[i]);
    }
}

TLFS_PROGRAM_TEST(TL0551, .user = true)

REGISTER_TLFS_TEST(TL0551, test,
                   "CPUID leaves return the same values from user mode",
                   TLFS_SPEC_V6_0B, "8.11");
