/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.11 maps the guest state fields of the enlightened VMCS. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1229)
{
    enum { CR0_AM = 1 << 18, CR4_TSD = 1 << 2 };
    uint64_t cr0;
    __asm__ volatile ("mov %%cr0, %0" : "=r"(cr0));
    NESTED_CALL(cr0 & CR0_AM);
    NESTED_CALL(read_cr4() & CR4_TSD);
    /* The value matches the shadow, so there is no exit. */
    write_cr4(read_cr4());
    /* This write changes a masked bit. */
    write_cr4(read_cr4() & ~(uint64_t)CR4_TSD);
}

TLFS_GUEST(TL1229)
{
    SETUP_NESTED(TL1229);
    enum { CR0_AM = 1 << 18, CR4_TSD = 1 << 2 };
    vmcs->cr0_mask = CR0_AM;
    vmcs->cr0_shadow = CR0_AM;
    vmcs->cr4_mask = CR4_TSD;
    vmcs->cr4_shadow = CR4_TSD;
    EXPECT_CALL(vmcs, CR0_AM);
    EXPECT_CALL(vmcs, CR4_TSD);
    EXPECT_EXIT(vmcs, EXIT_CR_ACCESS);
    CHECK_EQ(vmcs->exit_qualification & 0xf, 4);
    CHECK_EQ(vmcs->guest_cr4 & CR4_TSD, 0);
    CHECK_EQ(vmcs->guest_cr0 & CR0_AM, 0);
}

TLFS_PROGRAM_TEST(TL1229, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1229, test,
                   "CR0 and CR4 masks and read shadows hide the real values",
                   TLFS_SPEC_V6_0B, "16.11");
