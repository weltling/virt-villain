/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 describes HvTranslateVirtualAddress. */
#include "tlfs/parent.h"

enum { READ = 1 };

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)code;
    const uint64_t pages[] = {TLFS_HYPERCALL_PAGE, PAGE(0), PAGE(1), PAGE(2), PAGE(3)};
    struct hv_output_translate_gva output;
    for (unsigned i = 0; i < 5; ++i) {
        PARENT_EQ(parent_translate(parent, vp, pages[i], READ, &output), 0);
        PARENT_EQ((uint32_t)output.result, 0);
        PARENT_EQ(output.gpa_page, pages[i] >> 12);
        /* The last page is RAM. */
        PARENT_EQ(output.result >> 40 & 1, i < 4);
    }
    return TEST_PASS;
}

TLFS_GUEST(TL0884)
{
    ENABLE_HYPERCALLS();
    wrmsr(MSR_SIMP, PAGE(0) | ENABLE);
    wrmsr(MSR_SIEFP, PAGE(1) | ENABLE);
    wrmsr(MSR_TSC_PAGE, PAGE(2) | ENABLE);
    PARENT_CALL(0);
}

TLFS_PROGRAM_TEST(TL0884,
                  .privileges = TLFS_HV_ACCESS_HYPERCALL | TLFS_ACCESS_SYNIC | TLFS_ACCESS_CLOCK |
                                TLFS_ACCESS_TSC_PAGE, .call = call)

REGISTER_TLFS_TEST(TL0884, test,
                   "Translation marks overlay pages",
                   TLFS_SPEC_V6_0B, "9.4");
