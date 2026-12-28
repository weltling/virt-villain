/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.11 maps the exit information fields of the enlightened VMCS. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1276)
{
    apic_enable();
    self_ipi(VECTOR_A);
    irq_on();
    NESTED_CALL(state->interrupts);
}

TLFS_GUEST(TL1276)
{
    SETUP_NESTED(TL1276);
    /* Second level tables that map the first 2 MiB and the APIC one to one. */
    build_ept(0);
    vmcs->processor_controls = vmx_control(state, MSR_VMX_PROC, PROC_SECONDARY | PROC_MSR_BITMAPS);
    vmcs->secondary_controls = vmx_control(state, MSR_VMX_SECONDARY, SECONDARY_EPT);
    vmcs->ept_root = PAGE(0) | EPT_WRITE_BACK;
    /* The interrupt stack is not mapped in the second level tables. */
    uint64_t stack = TLFS_PROGRAM_IST + TLFS_STATE_PAGE / TLFS_STATE_VPS - 8;
    store(ept_entry(0, stack), 0);
    EXPECT_EXIT(vmcs, EXIT_EPT_VIOLATION);
    CHECK_EQ(vmcs->exit_gpa >> 12, stack >> 12);
    CHECK_EQ(vmcs->vectoring_info >> 31, 1);
    CHECK_EQ(vmcs->vectoring_info & 0xff, VECTOR_A);
    store(ept_entry(0, stack), (stack & ~UINT64_C(0xfff)) | EPT_ALL);
    vmcs->entry_interruption = vmcs->vectoring_info;
    EXPECT_CALL(vmcs, 1);
}

TLFS_PROGRAM_TEST(TL1276, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1276, test,
                   "Vectoring field reports an interrupt that was being delivered",
                   TLFS_SPEC_V6_0B, "16.11");
