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
    /* 32 bit tables in PAGE(8), PAE tables in PAGE(9) and four levels in PAGE(10). */
    const uint64_t pte = PTE_RW | PTE_USER, large = PTE_LARGE | PTE_RW, high = UINT64_C(1) << 30;
    static struct parent_state saved;
    uint32_t *directory = parent_memory(parent, PAGE(8)), *table = parent_memory(parent, PAGE(12));
    uint64_t *pae = parent_memory(parent, PAGE(13));
    directory[1] = (uint32_t)(PAGE(12) | pte);
    directory[2] = (uint32_t)large;
    table[3] = (uint32_t)(PAGE(2) | pte);
    *entry(parent, PAGE(9), 0) = PAGE(11) | PTE_PRESENT;
    *entry(parent, PAGE(10), 0) = PAGE(14) | pte;
    *entry(parent, PAGE(14), 0) = PAGE(11) | pte;
    *entry(parent, PAGE(14), 1) = large;
    *entry(parent, PAGE(11), 1) = PAGE(13) | pte;
    *entry(parent, PAGE(11), 2) = large;
    pae[3] = PAGE(3) | pte;
    PARENT_TRY(parent_save(parent, vp, &saved));
    PARENT_TRY(parent_enter(parent, vp, MODE_PAGING32, PAGE(8), 0));
    PARENT_TRY(translate(parent, vp, 0x403000, READ, 0, PAGE(2)));
    PARENT_TRY(translate(parent, vp, 0x800000 + PAGE(4), READ, 0, PAGE(4)));
    PARENT_TRY(translate(parent, vp, 0x404000, READ, HV_TRANSLATE_GVA_PAGE_NOT_PRESENT, 0));
    PARENT_TRY(parent_enter(parent, vp, MODE_PAE, PAGE(9), 0));
    PARENT_TRY(translate(parent, vp, 0x203000, READ, 0, PAGE(3)));
    PARENT_TRY(translate(parent, vp, 0x400000 + PAGE(4), READ, 0, PAGE(4)));
    PARENT_TRY(parent_enter(parent, vp, MODE_LONG, PAGE(10), 0));
    PARENT_TRY(translate(parent, vp, 0x203000, READ, 0, PAGE(3)));
    PARENT_TRY(translate(parent, vp, 0x400000 + PAGE(4), READ, 0, PAGE(4)));
    PARENT_TRY(translate(parent, vp, high + PAGE(4), READ, 0, PAGE(4)));
    PARENT_TRY(parent_enter(parent, vp, MODE_PROTECTED, 0, 0));
    PARENT_TRY(translate(parent, vp, PAGE(5), READ, 0, PAGE(5)));
    return parent_restore(parent, vp, &saved);
}

TLFS_GUEST(TL0853)
{
    PARENT_CALL(0);
}

TLFS_PROGRAM_TEST(TL0853, .call = call)

REGISTER_TLFS_TEST(TL0853, test,
                   "Translation follows the paging mode of the VP and its page sizes",
                   TLFS_SPEC_V6_0B, "9.4");
