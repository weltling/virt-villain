/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.11 maps the exit information fields of the enlightened VMCS. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1280)
{
    enum { CR4_DE = 1 << 3, MSR_FS_BASE = 0xc0000100 };
    write_cr4(read_cr4() | CR4_DE);
    write_cr3(read_cr3());
    __asm__ volatile ("mov %w0, %%es" :: "r"(0x33));
    wrmsr(MSR_FS_BASE, PAGE(3));
    __asm__ volatile ("lea 1f(%%rip), %%rax; mov %%rax, %0; stc; 1: vmcall"
                      : "=m"(SHARED[0]) :: "rax", "memory", "cc");
}

TLFS_GUEST(TL1280)
{
    SETUP_NESTED(TL1280);
    enum { CR4_DE = 1 << 3 };
    EXPECT_EXIT(vmcs, EXIT_VMCALL);
    CHECK_EQ(vmcs->guest_rip, SHARED[0]);
    CHECK_EQ(vmcs->guest_rflags & 1, 1);
    CHECK_EQ(vmcs->guest_cr4 & CR4_DE, CR4_DE);
    CHECK_EQ(vmcs->guest_selector[SEGMENT_ES], 0x33);
    CHECK_EQ(vmcs->guest_base[SEGMENT_FS], PAGE(3));
    CHECK_EQ(vmcs->guest_cr3, read_cr3());
}

TLFS_PROGRAM_TEST(TL1280, .nested = true, .privileges = TLFS_ACCESS_APIC, .user = true)

REGISTER_TLFS_TEST(TL1280, test,
                   "Guest state fields are saved on exit",
                   TLFS_SPEC_V6_0B, "16.11");
