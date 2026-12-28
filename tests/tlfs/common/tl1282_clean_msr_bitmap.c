/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.5 lets the hypervisor cache the fields whose clean bit is set. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1282)
{
    for (unsigned i = 0; i < 2; ++i)
        rdmsr(MSR_KERNEL_GS);
    NESTED_CALL(1);
}

TLFS_GUEST(TL1282)
{
    SETUP_NESTED(TL1282);
    store8(PAGE(26) + 1024 + 0x102 / 8, 1 << 2);
    vmcs->msr_bitmap = PAGE(26);
    EXPECT_EXIT(vmcs, EXIT_MSR_READ);
    SKIP_INSTRUCTION(vmcs);
    /* The bit of the changed group must be clear, all others can stay set. */
    state->clean = CLEAN_ALL & ~CLEAN_MSR_BITMAP;
    vmcs->msr_bitmap = NESTED_MSR_BITMAP;
    EXPECT_CALL(vmcs, 1);
}

TLFS_PROGRAM_TEST(TL1282, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1282, test,
                   "Cleared MSR_BITMAP bit reloads the group",
                   TLFS_SPEC_V6_0B, "16.5");
