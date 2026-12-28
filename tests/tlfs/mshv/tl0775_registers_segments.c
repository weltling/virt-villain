/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.9 lets the parent read and write the registers of a virtual processor. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)code;
    static const struct {
        uint32_t name;
        struct hv_x64_segment_register value;
    } expected[] = {
        {MSHV_CS, {0, UINT32_MAX, 0x08, 0xa09b}},
        {MSHV_SS, {0, UINT32_MAX, 0x10, 0xc093}},
        {MSHV_DS, {0, UINT32_MAX, 0x10, 0xc093}},
        {MSHV_ES, {0, UINT32_MAX, 0x33, 0xc0f3}},
        {MSHV_FS, {0x5000, UINT32_MAX, 0x33, 0xc0f3}},
        {MSHV_TR, {TLFS_STATE_TSS, 103, 0x38, 0x8b}},
    };
    union hv_register_value value;
    for (unsigned i = 0; i < sizeof(expected) / sizeof(*expected); ++i) {
        PARENT_TRY(parent_get_value(parent, vp, expected[i].name, &value));
        PARENT_TRY(mshv_check_segment_value(expected[i].name, &expected[i].value, &value.segment));
    }
    PARENT_TRY(parent_get_value(parent, vp, MSHV_GS, &value));
    PARENT_EQ(value.segment.base, TLFS_STATE_DATA + offsetof(struct tlfs_state_data, vp));
    value.segment = (struct hv_x64_segment_register){0x6000, UINT32_MAX, 0x10, 0xc093};
    PARENT_TRY(parent_set_value(parent, vp, MSHV_FS, value));
    value.segment = (struct hv_x64_segment_register){PAGE(0), 0xfff, 0x40, 0x82};
    return parent_set_value(parent, vp, MSHV_LDTR, value);
}

TLFS_GUEST(TL0775)
{
    enum { MSR_FS_BASE = 0xc0000100 };
    uint16_t fs, ldtr;
    __asm__ volatile ("mov %w0, %%fs; mov %w0, %%es" :: "r"(0x33));
    wrmsr(MSR_FS_BASE, 0x5000);
    PARENT_CALL(0);
    __asm__ volatile ("mov %%fs, %0; sldt %1" : "=m"(fs), "=m"(ldtr));
    CHECK_EQ(fs, 0x10);
    CHECK_EQ(rdmsr(MSR_FS_BASE), 0x6000);
    CHECK_EQ(ldtr, 0x40);
    CHECK_EQ(load(PAGE(0)), 0);
}

TLFS_PROGRAM_TEST(TL0775, .call = call)

REGISTER_TLFS_TEST(TL0775, test,
                   "Segment registers pass between the parent and the guest",
                   TLFS_SPEC_V6_0B, "7.9");
