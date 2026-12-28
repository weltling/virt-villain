/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 8.11 defines the hypervisor leaves, which do not depend on the mode of the
 * caller.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0552)
{
    uint32_t regs[4];
    /* CPUID and RET. */
    store32(PAGE(0), 0xc3a20f);
    for (uint32_t leaf = 0x40000000; leaf <= 0x40000006; ++leaf) {
        cpuid(leaf, regs);
        state->regs32[REG32_EAX] = leaf;
        state->regs32[REG32_ECX] = 0;
        call32(state, PAGE(0), 0);
        for (unsigned i = 0; i < 4; ++i)
            CHECK_EQ(state->regs32[i], regs[i]);
    }
}

TLFS_PROGRAM_TEST(TL0552)

REGISTER_TLFS_TEST(TL0552, test,
                   "CPUID leaves return the same values from compatibility mode",
                   TLFS_SPEC_V6_0B, "8.11");
