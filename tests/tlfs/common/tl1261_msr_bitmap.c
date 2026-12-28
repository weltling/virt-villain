/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.11 maps the control fields of the enlightened VMCS. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1261)
{
    rdmsr(MSR_LSTAR);
    NESTED_CALL(1);
    rdmsr(MSR_KERNEL_GS);
    wrmsr(MSR_KERNEL_GS, MARK(1));
}

TLFS_GUEST(TL1261)
{
    SETUP_NESTED(TL1261);
    enum { READ_HIGH = 1024, WRITE_HIGH = 3072 };
    /* The upper halves of the bitmap cover the MSRs from 0xc0000000. */
    store8(PAGE(26) + READ_HIGH + 0x102 / 8, 1 << 2);
    store8(PAGE(26) + WRITE_HIGH + 0x102 / 8, 1 << 2);
    vmcs->msr_bitmap = PAGE(26);
    EXPECT_CALL(vmcs, 1);
    EXPECT_EXIT(vmcs, EXIT_MSR_READ);
    CHECK_EQ(state->nested[NESTED_RCX], MSR_KERNEL_GS);
    SKIP_INSTRUCTION(vmcs);
    EXPECT_EXIT(vmcs, EXIT_MSR_WRITE);
    CHECK_EQ(state->nested[NESTED_RCX], MSR_KERNEL_GS);
    CHECK_EQ((uint32_t)state->nested[NESTED_RAX], (uint32_t)MARK(1));
}

TLFS_PROGRAM_TEST(TL1261, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1261, test,
                   "MSR bitmap selects the MSRs that exit",
                   TLFS_SPEC_V6_0B, "16.11");
