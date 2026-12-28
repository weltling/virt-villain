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

/* Page table entry in guest RAM. */
static uint64_t *entry(struct tlfs_parent *parent, uint64_t table, unsigned index)
{
    return (uint64_t *)parent_memory(parent, table) + index;
}

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)code;
    enum { DENIED = HV_TRANSLATE_GVA_PRIVILEGE_VIOLATION };
    const unsigned indices[] = {0, 0, WINDOW(0) >> 21};
    PARENT_TRY(translate(parent, vp, WINDOW(0), READ | WRITE | EXECUTE, 0, PAGE(0)));
    /* The VP is stopped, so the tables that also map its code can change meanwhile. */
    for (unsigned i = 0; i < 3; ++i) {
        uint64_t *pointer = entry(parent, TLFS_STATE_BASE + i * TLFS_STATE_PAGE, indices[i]);
        uint64_t old = *pointer;
        *pointer = old & ~PTE_WRITE;
        PARENT_TRY(translate(parent, vp, WINDOW(0), WRITE, DENIED, 0));
        PARENT_TRY(translate(parent, vp, WINDOW(0), READ, 0, PAGE(0)));
        *pointer = old | PTE_NX;
        PARENT_TRY(translate(parent, vp, WINDOW(0), EXECUTE, DENIED, 0));
        PARENT_TRY(translate(parent, vp, WINDOW(0), READ, 0, PAGE(0)));
        *pointer = old & ~PTE_PRESENT;
        PARENT_TRY(translate(parent, vp, WINDOW(0), READ, HV_TRANSLATE_GVA_PAGE_NOT_PRESENT, 0));
        *pointer = old;
    }
    /* The page size bit is reserved in the top level. */
    *entry(parent, TLFS_STATE_BASE, 0) |= PTE_LARGE;
    PARENT_TRY(translate(parent, vp, WINDOW(0), READ, HV_TRANSLATE_GVA_INVALID_PAGE_TABLE_FLAGS,
                         0));
    *entry(parent, TLFS_STATE_BASE, 0) &= ~PTE_LARGE;
    return TEST_PASS;
}

TLFS_GUEST(TL0868)
{
    map(0, PAGE(0) | PTE_RW | PTE_USER);
    PARENT_CALL(0);
}

TLFS_PROGRAM_TEST(TL0868, .user = true, .call = call)

REGISTER_TLFS_TEST(TL0868, test,
                   "Every table level can restrict an address and has reserved bits",
                   TLFS_SPEC_V6_0B, "9.4");
