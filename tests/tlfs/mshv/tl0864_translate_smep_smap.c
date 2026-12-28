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
    enum { DENIED = HV_TRANSLATE_GVA_PRIVILEGE_VIOLATION, SMEP = 1 << 20, SMAP = 1 << 21 };
    uint64_t cr4, rflags;
    PARENT_TRY(parent_get(parent, vp, MSHV_CR4, &cr4));
    PARENT_TRY(parent_get(parent, vp, MSHV_RFLAGS, &rflags));
    PARENT_TRY(translate(parent, vp, WINDOW(0), READ | EXECUTE, 0, PAGE(0)));
    PARENT_TRY(parent_set(parent, vp, MSHV_CR4, cr4 | SMEP));
    PARENT_TRY(translate(parent, vp, WINDOW(0), READ, 0, PAGE(0)));
    PARENT_TRY(translate(parent, vp, WINDOW(0), EXECUTE, DENIED, 0));
    PARENT_TRY(parent_set(parent, vp, MSHV_CR4, cr4 | SMAP));
    PARENT_TRY(translate(parent, vp, WINDOW(0), READ, DENIED, 0));
    /* RFLAGS.AC suspends SMAP. */
    PARENT_TRY(parent_set(parent, vp, MSHV_RFLAGS, rflags | 1 << 18));
    PARENT_TRY(translate(parent, vp, WINDOW(0), READ, 0, PAGE(0)));
    PARENT_TRY(parent_set(parent, vp, MSHV_RFLAGS, rflags));
    return parent_set(parent, vp, MSHV_CR4, cr4);
}

TLFS_GUEST(TL0864)
{
    uint32_t regs[4];
    __asm__ volatile ("cpuid" : "=a"(regs[0]), "=b"(regs[1]), "=c"(regs[2]), "=d"(regs[3])
                      : "a"(7), "c"(0));
    /* The processor needs SMEP and SMAP. */
    if (!(regs[1] >> 7 & 1) || !(regs[1] >> 20 & 1))
        UNSUPPORTED();
    map(0, PAGE(0) | PTE_RW | PTE_USER);
    PARENT_CALL(0);
}

TLFS_PROGRAM_TEST(TL0864, .user = true, .call = call)

REGISTER_TLFS_TEST(TL0864, test,
                   "Translation applies SMEP and SMAP to user pages",
                   TLFS_SPEC_V6_0B, "9.4");
