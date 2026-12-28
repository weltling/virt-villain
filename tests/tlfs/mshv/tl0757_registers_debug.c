/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.8 lets the parent read and write the registers of a virtual processor. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)code;
    for (unsigned i = 0; i < 4; ++i) {
        PARENT_TRY(parent_expect(parent, vp, REG_DR0 + i, MARK(i)));
        PARENT_TRY(parent_set(parent, vp, REG_DR0 + i, MARK(0x100 + i)));
    }
    PARENT_TRY(parent_expect(parent, vp, REG_DR6, 0xffff0ff1));
    PARENT_TRY(parent_expect(parent, vp, REG_DR7, 0x500));
    PARENT_TRY(parent_set(parent, vp, REG_DR6, 0xffff0ff2));
    return parent_set(parent, vp, REG_DR7, 0x600);
}

TLFS_GUEST(TL0757)
{
    uint64_t values[6];
    __asm__ volatile ("mov %0, %%dr0; mov %1, %%dr1; mov %2, %%dr2; mov %3, %%dr3"
                      :: "r"(MARK(0)), "r"(MARK(1)), "r"(MARK(2)), "r"(MARK(3)));
    __asm__ volatile ("mov %0, %%dr6; mov %1, %%dr7"
                      :: "r"(UINT64_C(0xffff0ff1)), "r"(UINT64_C(0x500)));
    PARENT_CALL(0);
    __asm__ volatile ("mov %%dr0, %0; mov %%dr1, %1; mov %%dr2, %2; mov %%dr3, %3"
                      : "=r"(values[0]), "=r"(values[1]), "=r"(values[2]), "=r"(values[3]));
    __asm__ volatile ("mov %%dr6, %0; mov %%dr7, %1" : "=r"(values[4]), "=r"(values[5]));
    for (unsigned i = 0; i < 4; ++i)
        CHECK_EQ(values[i], MARK(0x100 + i));
    CHECK_EQ(values[4], 0xffff0ff2);
    CHECK_EQ(values[5], 0x600);
    __asm__ volatile ("mov %0, %%dr7" :: "r"(UINT64_C(0x400)));
}

TLFS_PROGRAM_TEST(TL0757, .call = call)

REGISTER_TLFS_TEST(TL0757, test,
                   "Debug registers pass between the parent and the guest",
                   TLFS_SPEC_V6_0B, "7.8");
