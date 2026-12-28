/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.11 maps the host state fields of the enlightened VMCS. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1238)
{
    NESTED_CALL(1);
    NESTED_CALL(2);
}

TLFS_GUEST(TL1238)
{
    SETUP_NESTED(TL1238);
    enum { CR0_AM = 1 << 18, CR4_DE = 1 << 3, MSR_FS_BASE = 0xc0000100 };
    const uint64_t pat = UINT64_C(0x0007010600070106);
    uint64_t space = build_space(0), cr0;
    uint16_t selector[4];
    store(PAGE(4), MARK(4));
    store(PAGE(3), PAGE(4) | PTE_RW);
    vmcs->host_es = 0x20;
    vmcs->host_fs = 0x18;
    vmcs->host_fs_base = PAGE(5);
    vmcs->host_cr0 |= CR0_AM;
    vmcs->host_cr3 = space;
    vmcs->host_cr4 |= CR4_DE;
    vmcs->host_pat = pat;
    vmcs->host_sysenter_cs = 0x20;
    vmcs->host_sysenter_esp = PAGE(6);
    vmcs->host_sysenter_eip = PAGE(7);
    EXPECT_CALL(vmcs, 1);
    __asm__ volatile ("mov %%ds, %0; mov %%es, %1; mov %%fs, %2; mov %%cr0, %3"
                      : "=m"(selector[0]), "=m"(selector[1]), "=m"(selector[2]), "=r"(cr0));
    CHECK_EQ(selector[0], 0x10);
    CHECK_EQ(selector[1], 0x20);
    CHECK_EQ(selector[2], 0x18);
    CHECK_EQ(rdmsr(MSR_FS_BASE), PAGE(5));
    CHECK_EQ(cr0 & CR0_AM, CR0_AM);
    CHECK_EQ(read_cr3(), space);
    CHECK_EQ(load(WINDOW(0)), MARK(4));
    CHECK_EQ(read_cr4() & CR4_DE, CR4_DE);
    CHECK_EQ(rdmsr(MSR_PAT), pat);
    CHECK_EQ(rdmsr(0x174), 0x20);
    CHECK_EQ(rdmsr(0x175), PAGE(6));
    CHECK_EQ(rdmsr(0x176), PAGE(7));
    CHECK_EQ(rdmsr(MSR_EFER), vmcs->host_efer);
    EXPECT_CALL(vmcs, 2);
}

TLFS_PROGRAM_TEST(TL1238, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1238, test,
                   "Host selectors, control registers and MSRs are loaded on exit",
                   TLFS_SPEC_V6_0B, "16.11");
