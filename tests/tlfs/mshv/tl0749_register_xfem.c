/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.8 lets the parent read and write the registers of a virtual processor. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)code;
    PARENT_TRY(parent_expect(parent, vp, REG_XFEM, 7));
    return parent_set(parent, vp, REG_XFEM, 3);
}

TLFS_GUEST(TL0749)
{
    uint32_t regs[4];
    cpuid(1, regs);
    /* The processor needs XSAVE and AVX. */
    if ((regs[2] >> 26 & 5) != 5)
        UNSUPPORTED();
    write_cr4(read_cr4() | 1U << 18);
    __asm__ volatile ("xsetbv" :: "a"(7), "d"(0), "c"(0));
    PARENT_CALL(0);
    uint32_t eax, edx;
    __asm__ volatile ("xgetbv" : "=a"(eax), "=d"(edx) : "c"(0));
    CHECK_EQ(eax, 3);
    CHECK_EQ(edx, 0);
}

TLFS_PROGRAM_TEST(TL0749, .call = call)

REGISTER_TLFS_TEST(TL0749, test,
                   "XFEM passes between the parent and the guest",
                   TLFS_SPEC_V6_0B, "7.8");
