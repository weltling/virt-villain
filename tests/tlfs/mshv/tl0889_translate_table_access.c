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

static test_result_t prepare(struct tlfs_parent *parent)
{
    const uint64_t entry = PAGE(0) | PTE_RW;
    uint8_t *table = parent_map(parent, NO_RAM(0), ACCESS_READ);
    PARENT_EQ(table != NULL, 1);
    memcpy(table, &entry, sizeof(entry));
    return TEST_PASS;
}

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)code;
    enum { GVA = 0x800000, NO_WRITE_ACCESS = 6 };
    struct hv_output_translate_gva output;
    uint64_t *directory = parent_memory(parent, TLFS_STATE_BASE + 2 * TLFS_STATE_PAGE);
    /* The translation itself does not need a mapping of the GPA. */
    PARENT_TRY(translate(parent, vp, WINDOW(0), READ, 0, NO_RAM(3)));
    directory[GVA >> 21] = NO_RAM(2) | PTE_RW;
    PARENT_EQ(parent_translate(parent, vp, GVA, READ, &output), 0);
    PARENT_EQ((uint32_t)output.result, HV_TRANSLATE_GVA_GPA_UNMAPPED);
    /* A read only table works as long as no bit has to be set. */
    directory[GVA >> 21] = NO_RAM(0) | PTE_RW;
    PARENT_TRY(translate(parent, vp, GVA, READ, 0, PAGE(0)));
    PARENT_EQ(parent_translate(parent, vp, GVA, READ | SET_BITS, &output), 0);
    PARENT_EQ((uint32_t)output.result, NO_WRITE_ACCESS);
    directory[GVA >> 21] = 0;
    return TEST_PASS;
}

TLFS_GUEST(TL0889)
{
    map(0, NO_RAM(3) | PTE_RW);
    /* The first access makes the driver map the page. */
    CHECK_EQ(load(NO_RAM(0)) & PTE_PRESENT, PTE_PRESENT);
    PARENT_CALL(0);
}

TLFS_PROGRAM_TEST(TL0889, .call = call, .prepare = prepare)

REGISTER_TLFS_TEST(TL0889, test,
                   "Translation reports a page table that it cannot read or update",
                   TLFS_SPEC_V6_0B, "9.4");
