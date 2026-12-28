/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.5 describes how a nested hypervisor activates an enlightened VMCS. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1185)
{
    /* RBX tells the two nested guests apart. */
    uint64_t which;
    __asm__ volatile ("" : "=b"(which));
    for (unsigned i = 0; i < 50; ++i)
        NESTED_CALL(which + i);
}

TLFS_GUEST(TL1185)
{
    SETUP_NESTED(TL1185);
    struct tlfs_vmcs *other = (struct tlfs_vmcs *)(uintptr_t)PAGE(0);
    uint64_t registers[2][16];
    build_vmcs(state, vp, other, PAGE(1), NESTED_ENTRY(TL1185));
    for (unsigned i = 0; i < 16; ++i) {
        registers[0][i] = registers[1][i] = state->nested[i];
    }
    registers[0][NESTED_RBX] = 0x1000;
    registers[1][NESTED_RBX] = 0x2000;
    for (unsigned i = 0; i < 100; ++i) {
        struct tlfs_vmcs *current = i & 1 ? other : vmcs;
        use_vmcs(vp, (uintptr_t)current);
        for (unsigned j = 0; j < 16; ++j)
            state->nested[j] = registers[i & 1][j];
        /* Every switch starts with a launch. */
        CHECK_EQ(vmclear((uintptr_t)current), 0);
        state->launched = 0;
        EXPECT_CALL(current, (i & 1 ? 0x2000 : 0x1000) + i / 2);
        for (unsigned j = 0; j < 16; ++j)
            registers[i & 1][j] = state->nested[j];
    }
}

TLFS_PROGRAM_TEST(TL1185, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1185, test,
                   "Two enlightened VMCSs alternate on one VP",
                   TLFS_SPEC_V6_0B, "16.5");
