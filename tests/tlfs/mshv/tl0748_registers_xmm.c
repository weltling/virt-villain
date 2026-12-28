/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.8 lets the parent read and write the registers of a virtual processor. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)code;
    for (unsigned i = 0; i < 16; ++i) {
        union hv_register_value value;
        PARENT_TRY(parent_get_value(parent, vp, MSHV_XMM0 + i, &value));
        PARENT_EQ(value.words[0], MARK(2 * i));
        PARENT_EQ(value.words[1], MARK(2 * i + 1));
        value.words[0] = MARK(0x100 + 2 * i);
        value.words[1] = MARK(0x101 + 2 * i);
        PARENT_TRY(parent_set_value(parent, vp, MSHV_XMM0 + i, value));
    }
    return TEST_PASS;
}

TLFS_GUEST(TL0748)
{
    for (unsigned i = 0; i < 32; ++i)
        store(PAGE(0) + 8 * i, MARK(i));
    __asm__ volatile (".irp n, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15\n\t"
                      "movups 16 * \\n(%[in]), %%xmm\\n\n\t"
                      ".endr\n\t"
                      "out %%al, %[port]\n\t"
                      ".irp n, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15\n\t"
                      "movups %%xmm\\n, 16 * \\n(%[out])\n\t"
                      ".endr"
                      :: [in] "r"(PAGE(0)), [out] "r"(PAGE(1)), "a"(TLFS_HOST_PARENT),
                         [port] "i"(TLFS_STATE_HOST_PORT) : "memory");
    for (unsigned i = 0; i < 32; ++i)
        CHECK_EQ(load(PAGE(1) + 8 * i), MARK(0x100 + i));
}

TLFS_PROGRAM_TEST(TL0748, .call = call)

REGISTER_TLFS_TEST(TL0748, test,
                   "XMM registers pass between the parent and the guest",
                   TLFS_SPEC_V6_0B, "7.8");
