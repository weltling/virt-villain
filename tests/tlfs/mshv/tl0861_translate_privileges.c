/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 describes HvTranslateVirtualAddress. */
#include "tlfs/parent.h"

/* Translates and compares the result code and, when there is one, the page. */
static test_result_t translate(struct tlfs_parent *parent, unsigned vp, uint64_t gva,
                               uint64_t flags, unsigned code, uint64_t gpa)
{
    struct hv_output_translate_gva output;
    PARENT_EQ(parent_translate(parent, vp, gva, flags, &output), 0);
    if ((uint32_t)output.result != code || (!code && output.gpa_page != gpa >> 12))
        TFAIL("GVA 0x%" PRIx64 " flags 0x%" PRIx64 ": result=%u page=0x%" PRIx64
              " expected=%u page=0x%" PRIx64, gva, flags, (uint32_t)output.result,
              output.gpa_page, code, gpa >> 12);
    return TEST_PASS;
}

enum { READ = 1, WRITE = 2, EXECUTE = 4, EXEMPT = 8, SET_BITS = 16, FLUSH_INHIBIT = 32 };

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)code;
    enum { DENIED = HV_TRANSLATE_GVA_PRIVILEGE_VIOLATION };
    static struct parent_state saved;
    union hv_register_value segment;
    uint64_t cr0;
    PARENT_TRY(parent_save(parent, vp, &saved));
    PARENT_TRY(parent_get(parent, vp, MSHV_CR0, &cr0));
    /* A supervisor write to a read only page depends on CR0.WP. */
    PARENT_TRY(translate(parent, vp, WINDOW(0), WRITE, DENIED, 0));
    PARENT_TRY(parent_set(parent, vp, MSHV_CR0, cr0 & ~UINT64_C(0x10000)));
    PARENT_TRY(translate(parent, vp, WINDOW(0), WRITE, 0, PAGE(0)));
    PARENT_TRY(parent_set(parent, vp, MSHV_CR0, cr0));
    PARENT_TRY(translate(parent, vp, WINDOW(1), READ | WRITE, 0, PAGE(1)));
    PARENT_TRY(translate(parent, vp, WINDOW(0), READ | WRITE, DENIED, 0));
    PARENT_TRY(translate(parent, vp, WINDOW(2), READ | EXECUTE, DENIED, 0));
    /* The privilege level of the VP is that of SS. */
    segment.segment = (struct hv_x64_segment_register){0, UINT32_MAX, 0x33, 0xc0f3};
    PARENT_TRY(parent_set_value(parent, vp, MSHV_SS, segment));
    segment.segment = (struct hv_x64_segment_register){0, UINT32_MAX, 0x2b, 0xa0fb};
    PARENT_TRY(parent_set_value(parent, vp, MSHV_CS, segment));
    PARENT_TRY(translate(parent, vp, WINDOW(0), READ, 0, PAGE(0)));
    PARENT_TRY(translate(parent, vp, WINDOW(0), WRITE, DENIED, 0));
    PARENT_TRY(translate(parent, vp, WINDOW(1), READ, DENIED, 0));
    PARENT_TRY(translate(parent, vp, WINDOW(1), READ | EXEMPT, 0, PAGE(1)));
    return parent_restore(parent, vp, &saved);
}

TLFS_GUEST(TL0861)
{
    map(0, PAGE(0) | PTE_PRESENT | PTE_USER);
    map(1, PAGE(1) | PTE_RW);
    map(2, PAGE(2) | PTE_RW | PTE_USER | PTE_NX);
    PARENT_CALL(0);
}

TLFS_PROGRAM_TEST(TL0861, .user = true, .call = call)

REGISTER_TLFS_TEST(TL0861, test,
                   "Translation checks the page rights against the privilege level",
                   TLFS_SPEC_V6_0B, "9.4");
