/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 describes HvTranslateVirtualAddress. */
#include "tlfs/parent.h"

enum { READ = 1 };

/* Page table entry in guest RAM. */
static uint64_t *entry(struct tlfs_parent *parent, uint64_t table, unsigned index)
{
    return (uint64_t *)parent_memory(parent, table) + index;
}

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)code;
    /* Every PAT entry selects another type where possible. */
    const uint64_t pat = UINT64_C(0x0001040506070600);
    const uint64_t gva = 0x800000;
    uint64_t *small = entry(parent, TLFS_STATE_PT, 0), saved_pat;
    uint64_t *large = entry(parent, TLFS_STATE_BASE + 2 * TLFS_STATE_PAGE, (unsigned)(gva >> 21));
    struct hv_output_translate_gva output;
    PARENT_TRY(parent_get(parent, vp, REG_PAT, &saved_pat));
    PARENT_TRY(parent_set(parent, vp, REG_PAT, pat));
    for (unsigned i = 0; i < 8; ++i) {
        /* PWT, PCD and PAT form the index. A large page has the PAT bit at position 12. */
        *small = PAGE(0) | PTE_RW | (uint64_t)(i & 3) << 3 | (uint64_t)(i >> 2) << 7;
        *large = PTE_LARGE | PTE_RW | (uint64_t)(i & 3) << 3 | (uint64_t)(i >> 2) << 12;
        PARENT_EQ(parent_translate(parent, vp, WINDOW(0), READ, &output), 0);
        PARENT_EQ((uint32_t)output.result, 0);
        PARENT_EQ(output.result >> 32 & 0xff, pat >> 8 * i & 0xff);
        PARENT_EQ(parent_translate(parent, vp, gva + PAGE(0), READ, &output), 0);
        PARENT_EQ((uint32_t)output.result, 0);
        PARENT_EQ(output.result >> 32 & 0xff, pat >> 8 * i & 0xff);
    }
    return parent_set(parent, vp, REG_PAT, saved_pat);
}

TLFS_GUEST(TL0878)
{
    PARENT_CALL(0);
}

TLFS_PROGRAM_TEST(TL0878, .call = call)

REGISTER_TLFS_TEST(TL0878, test,
                   "Translation reports the cache type of each PAT entry",
                   TLFS_SPEC_V6_0B, "9.4");
