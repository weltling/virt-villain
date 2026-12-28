/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.11 maps the guest state fields of the enlightened VMCS. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1225)
{
    uint64_t cr0, dr7;
    __asm__ volatile ("mov %%cr0, %0; mov %%dr7, %1" : "=r"(cr0), "=r"(dr7));
    NESTED_CALL(cr0);
    NESTED_CALL(read_cr3());
    NESTED_CALL(read_cr4());
    NESTED_CALL(dr7);
    /* The mapping exists only in the page tables of the nested guest. */
    NESTED_CALL(load(WINDOW(0)));
}

TLFS_GUEST(TL1225)
{
    SETUP_NESTED(TL1225);
    enum { CR0_AM = 1 << 18, CR4_DE = 1 << 3, LOAD_DEBUG = 1 << 2 };
    uint64_t cr0 = vmcs->guest_cr0 | CR0_AM, cr4 = vmcs->guest_cr4 | CR4_DE, space;
    store(PAGE(4), MARK(4));
    space = build_space(0);
    store(PAGE(3), PAGE(4) | PTE_RW);
    vmcs->guest_cr0 = cr0;
    vmcs->guest_cr3 = space;
    vmcs->guest_cr4 = cr4;
    vmcs->entry_controls = vmx_control(state, MSR_VMX_ENTRY, vmcs->entry_controls | LOAD_DEBUG);
    vmcs->guest_dr7 = 0x700;
    EXPECT_CALL(vmcs, cr0);
    EXPECT_CALL(vmcs, space);
    EXPECT_CALL(vmcs, cr4);
    EXPECT_CALL(vmcs, 0x700);
    EXPECT_CALL(vmcs, MARK(4));
    CHECK_EQ(vmcs->guest_cr3, space);
}

TLFS_PROGRAM_TEST(TL1225, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1225, test,
                   "Guest CR0, CR3, CR4 and DR7 fields reach the nested guest",
                   TLFS_SPEC_V6_0B, "16.11");
