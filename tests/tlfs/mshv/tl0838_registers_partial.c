/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.2 completes the elements before the first one that fails. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)code;
    struct {
        struct hv_vp_register_header header;
        struct hv_register_assoc regs[3];
    } input = {
        .header.vp_index = vp,
        .regs = {
            {.name = REG_LSTAR, .value.reg64 = 0x1000},
            {.name = REG_INVALID},
            {.name = REG_LSTAR, .value.reg64 = 0x2000},
        },
    };
    PARENT_EQ(parent_hypercall(parent, (int)vp, HVCALL_SET_VP_REGISTERS, 3, &input, sizeof(input),
                               NULL, 0) != 0, 1);
    return TEST_PASS;
}

TLFS_GUEST(TL0838)
{
    PARENT_CALL(0);
    CHECK_EQ(rdmsr(MSR_LSTAR), 0x1000);
}

TLFS_PROGRAM_TEST(TL0838, .call = call)

REGISTER_TLFS_TEST(TL0838, test,
                   "List with an invalid register keeps the values set before it",
                   TLFS_SPEC_V6_0B, "3.2");
