/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.11 maps the guest state fields of the enlightened VMCS. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1219)
{
    struct { uint16_t limit; uint64_t base; } __attribute__((packed)) table;
    __asm__ volatile ("sgdt %0" : "=m"(table));
    NESTED_CALL(table.base);
    NESTED_CALL(table.limit);
    __asm__ volatile ("sidt %0" : "=m"(table));
    NESTED_CALL(table.base);
    NESTED_CALL(table.limit);
}

TLFS_GUEST(TL1219)
{
    SETUP_NESTED(TL1219);
    vmcs->guest_gdtr_base = PAGE(3);
    vmcs->guest_gdtr_limit = 0x123;
    vmcs->guest_idtr_base = PAGE(4);
    vmcs->guest_idtr_limit = 0x456;
    EXPECT_CALL(vmcs, PAGE(3));
    EXPECT_CALL(vmcs, 0x123);
    EXPECT_CALL(vmcs, PAGE(4));
    EXPECT_CALL(vmcs, 0x456);
}

TLFS_PROGRAM_TEST(TL1219, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1219, test,
                   "Guest GDTR and IDTR fields reach the nested guest",
                   TLFS_SPEC_V6_0B, "16.11");
