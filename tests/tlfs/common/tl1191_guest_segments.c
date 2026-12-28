/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.11 maps the guest state fields of the enlightened VMCS. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1191)
{
    uint16_t selector[8];
    __asm__ volatile ("mov %%es, %0; mov %%cs, %1; mov %%ss, %2; mov %%ds, %3"
                      : "=m"(selector[0]), "=m"(selector[1]), "=m"(selector[2]),
                        "=m"(selector[3]));
    __asm__ volatile ("mov %%fs, %0; mov %%gs, %1; sldt %2; str %3"
                      : "=m"(selector[4]), "=m"(selector[5]), "=m"(selector[6]),
                        "=m"(selector[7]));
    for (unsigned i = 0; i < 8; ++i)
        store(PAGE(0) + 8 * i, selector[i]);
    uint64_t value;
    __asm__ volatile ("mov %%fs:16, %0" : "=r"(value));
    NESTED_CALL(value);
}

TLFS_GUEST(TL1191)
{
    SETUP_NESTED(TL1191);
    store(PAGE(1) + 16, MARK(1));
    for (unsigned i = 0; i < 6; ++i)
        if (i != SEGMENT_CS)
            vmcs->guest_selector[i] = (uint16_t)(0x100 * (i + 1));
    vmcs->guest_selector[SEGMENT_SS] = 0x210;
    vmcs->guest_base[SEGMENT_FS] = PAGE(1);
    vmcs->guest_limit[SEGMENT_FS] = 0xffff;
    vmcs->guest_attributes[SEGMENT_FS] = 0x4093;
    vmcs->guest_selector[SEGMENT_LDTR] = 0x700;
    vmcs->guest_limit[SEGMENT_LDTR] = 0x123;
    vmcs->guest_base[SEGMENT_LDTR] = PAGE(2);
    vmcs->guest_attributes[SEGMENT_LDTR] = 0x82;
    vmcs->guest_selector[SEGMENT_TR] = 0x800;
    uint16_t selector[8];
    for (unsigned i = 0; i < 8; ++i)
        selector[i] = vmcs->guest_selector[i];
    EXPECT_CALL(vmcs, MARK(1));
    for (unsigned i = 0; i < 8; ++i) {
        CHECK_EQ(load(PAGE(0) + 8 * i), selector[i]);
        CHECK_EQ(vmcs->guest_selector[i], selector[i]);
    }
    /* The exit saves the other fields unchanged. */
    CHECK_EQ(vmcs->guest_base[SEGMENT_FS], PAGE(1));
    CHECK_EQ(vmcs->guest_limit[SEGMENT_FS], 0xffff);
    CHECK_EQ(vmcs->guest_attributes[SEGMENT_FS], 0x4093);
    CHECK_EQ(vmcs->guest_limit[SEGMENT_LDTR], 0x123);
    CHECK_EQ(vmcs->guest_base[SEGMENT_LDTR], PAGE(2));
    CHECK_EQ(vmcs->guest_attributes[SEGMENT_LDTR], 0x82);
    CHECK_EQ(vmcs->guest_attributes[SEGMENT_CS], 0xa09b);
}

TLFS_PROGRAM_TEST(TL1191, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1191, test,
                   "Guest segment fields reach the nested guest and are saved on exit",
                   TLFS_SPEC_V6_0B, "16.11");
