/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.10.1 identifies the VP of a register call by its index. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)vp;
    (void)code;
    struct {
        struct hv_vp_register_header header;
        uint32_t name;
    } input = {.header.vp_index = 77, .name = MSHV_RIP};
    union hv_register_value value;
    PARENT_EQ(parent_hypercall(parent, -1, HVCALL_GET_VP_REGISTERS, 1, &input,
                               sizeof(input.header) + sizeof(input.name), &value, sizeof(value)),
              INVALID_VP_INDEX);
    return TEST_PASS;
}

TLFS_GUEST(TL0836)
{
    PARENT_CALL(0);
}

TLFS_PROGRAM_TEST(TL0836, .call = call)

REGISTER_TLFS_TEST(TL0836, test,
                   "Unknown VP index gives INVALID_VP_INDEX",
                   TLFS_SPEC_V6_0B, "7.10.1");
