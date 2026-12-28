/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 16.5 requires a cleared MSR_BITMAP bit after a change of an enlightened
 * bitmap.
 */
#include "tlfs/nested.h"

TLFS_NESTED(TL1299)
{
    for (unsigned i = 0; i < 4; ++i) {
        rdmsr(MSR_KERNEL_GS);
        NESTED_CALL(i);
    }
}

TLFS_GUEST(TL1299)
{
    SETUP_NESTED(TL1299);
    const uint64_t byte = PAGE(26) + 1024 + 0x102 / 8;
    uint32_t regs[4];
    cpuid(0x4000000a, regs);
    vmcs->msr_bitmap = PAGE(26);
    EXPECT_CALL(vmcs, 0);
    /* Without the enlightenment every entry sees the current bitmap. */
    state->clean = CLEAN_ALL;
    store8(byte, 1 << 2);
    EXPECT_EXIT(vmcs, EXIT_MSR_READ);
    SKIP_INSTRUCTION(vmcs);
    EXPECT_CALL(vmcs, 1);
    if (!(regs[0] & 1 << 19))
        UNSUPPORTED();
    vmcs->enlightenments = VMCS_MSR_BITMAP;
    state->clean = CLEAN_ALL & ~(CLEAN_ENLIGHTENMENTS | CLEAN_MSR_BITMAP);
    store8(byte, 0);
    EXPECT_CALL(vmcs, 2);
    store8(byte, 1 << 2);
    EXPECT_EXIT(vmcs, EXIT_MSR_READ);
}

TLFS_PROGRAM_TEST(TL1299, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1299, test,
                   "MSR bitmap change takes effect with and without the enlightenment",
                   TLFS_SPEC_V6_0B, "16.5");
