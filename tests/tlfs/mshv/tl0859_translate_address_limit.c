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
    static struct parent_state saved;
    PARENT_TRY(parent_save(parent, vp, &saved));
    PARENT_TRY(parent_enter(parent, vp, MODE_COMPATIBILITY, TLFS_STATE_BASE, 0));
    PARENT_TRY(translate(parent, vp, PAGE(0), READ, 0, PAGE(0)));
    PARENT_TRY(translate(parent, vp, UINT64_C(1) << 32 | PAGE(0), READ,
                         HV_TRANSLATE_GVA_PAGE_NOT_PRESENT, 0));
    return parent_restore(parent, vp, &saved);
}

TLFS_GUEST(TL0859)
{
    PARENT_CALL(0);
}

TLFS_PROGRAM_TEST(TL0859, .call = call)

REGISTER_TLFS_TEST(TL0859, test,
                   "Compatibility mode address above 4 GiB is out of range",
                   TLFS_SPEC_V6_0B, "9.4");
