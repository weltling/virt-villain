/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.11 maps the control fields of the enlightened VMCS. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1263)
{
    uint64_t cr8;
    __asm__ volatile ("mov %%cr8, %0" : "=r"(cr8));
    NESTED_CALL(cr8);
    __asm__ volatile ("mov %0, %%cr8" :: "r"(UINT64_C(9)));
    NESTED_CALL(1);
    __asm__ volatile ("mov %0, %%cr8" :: "r"(UINT64_C(2)));
    NESTED_CALL(2);
}

TLFS_GUEST(TL1263)
{
    SETUP_NESTED(TL1263);
    vmcs->processor_controls = vmx_control(state, MSR_VMX_PROC, PROC_TPR_SHADOW | PROC_MSR_BITMAPS);
    vmcs->virtual_apic = PAGE(26);
    store32(PAGE(26) + APIC_TPR, 0x50);
    EXPECT_CALL(vmcs, 5);
    vmcs->tpr_threshold = 4;
    EXPECT_CALL(vmcs, 1);
    CHECK_EQ(load32(PAGE(26) + APIC_TPR), 0x90);
    /* The TPR falls below the threshold. */
    EXPECT_EXIT(vmcs, EXIT_TPR);
    CHECK_EQ(load32(PAGE(26) + APIC_TPR), 0x20);
    vmcs->tpr_threshold = 0;
    EXPECT_CALL(vmcs, 2);
}

TLFS_PROGRAM_TEST(TL1263, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1263, test,
                   "Virtual APIC page holds the nested TPR and the threshold causes an exit",
                   TLFS_SPEC_V6_0B, "16.11");
