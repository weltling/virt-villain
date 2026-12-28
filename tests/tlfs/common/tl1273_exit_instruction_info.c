/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.11 maps the exit information fields of the enlightened VMCS. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1273)
{
    struct { uint16_t limit; uint64_t base; } __attribute__((packed)) table;
    __asm__ volatile ("sgdt %0" : "=m"(table));
    NESTED_CALL(1);
}

TLFS_GUEST(TL1273)
{
    SETUP_NESTED(TL1273);
    enum { SECONDARY_DESCRIPTOR = 1 << 2, EXIT_DESCRIPTOR_TABLE = 46 };
    vmcs->processor_controls = vmx_control(state, MSR_VMX_PROC, PROC_SECONDARY | PROC_MSR_BITMAPS);
    vmcs->secondary_controls = vmx_control(state, MSR_VMX_SECONDARY, SECONDARY_DESCRIPTOR);
    EXPECT_EXIT(vmcs, EXIT_DESCRIPTOR_TABLE);
    /* Address size 64 in bits 7 to 9 and SGDT in bits 28 and 29. */
    CHECK_EQ(vmcs->exit_instruction_info >> 7 & 7, 2);
    CHECK_EQ(vmcs->exit_instruction_info >> 28 & 3, 0);
    SKIP_INSTRUCTION(vmcs);
    EXPECT_CALL(vmcs, 1);
}

TLFS_PROGRAM_TEST(TL1273, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1273, test,
                   "Exit instruction information field reports the operands",
                   TLFS_SPEC_V6_0B, "16.11");
