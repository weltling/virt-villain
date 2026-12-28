/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.8 lets the parent read and write the registers of a virtual processor. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    PARENT_TRY(parent_expect(parent, vp, MSHV_CR4, parent->data->shared[0]));
    if (code)
        return TEST_PASS;
    PARENT_TRY(parent_expect(parent, vp, REG_CR2, MARK(0)));
    PARENT_TRY(parent_expect(parent, vp, REG_CR8, 3));
    PARENT_TRY(parent_set(parent, vp, REG_CR2, MARK(1)));
    PARENT_TRY(parent_set(parent, vp, REG_CR8, 7));
    return parent_set(parent, vp, MSHV_CR4, parent->data->shared[0] ^ CR4_PGE);
}

TLFS_GUEST(TL0753)
{
    uint64_t cr2 = MARK(0), cr8 = 3;
    __asm__ volatile ("mov %0, %%cr2; mov %1, %%cr8" :: "r"(cr2), "r"(cr8));
    SHARED[0] = read_cr4();
    PARENT_CALL(0);
    __asm__ volatile ("mov %%cr2, %0; mov %%cr8, %1" : "=r"(cr2), "=r"(cr8));
    CHECK_EQ(cr2, MARK(1));
    CHECK_EQ(cr8, 7);
    CHECK_EQ(read_cr4(), SHARED[0] ^ CR4_PGE);
    write_cr4(SHARED[0]);
    PARENT_CALL(1);
}

TLFS_PROGRAM_TEST(TL0753, .call = call)

REGISTER_TLFS_TEST(TL0753, test,
                   "CR2, CR4 and CR8 pass between the parent and the guest",
                   TLFS_SPEC_V6_0B, "7.8");
