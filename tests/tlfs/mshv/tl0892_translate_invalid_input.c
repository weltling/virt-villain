/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 describes HvTranslateVirtualAddress. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)code;
    struct hv_output_translate_gva output;
    PARENT_EQ(parent_translate(parent, vp, PAGE(0), 0, &output), INVALID_PARAMETER);
    PARENT_EQ(parent_translate(parent, vp, PAGE(0), 1 | UINT64_C(1) << 40, &output),
              INVALID_PARAMETER);
    const struct hv_input_translate_gva input = {.vp_index = 77, .flags = 1};
    PARENT_EQ(parent_hypercall(parent, -1, HVCALL_TRANSLATE_VIRTUAL_ADDRESS, 0, &input,
                               sizeof(input), &output, sizeof(output)), INVALID_VP_INDEX);
    return TEST_PASS;
}

TLFS_GUEST(TL0892)
{
    PARENT_CALL(0);
}

TLFS_PROGRAM_TEST(TL0892, .call = call)

REGISTER_TLFS_TEST(TL0892, test,
                   "Translation rejects missing flags, reserved flags and an unknown VP",
                   TLFS_SPEC_V6_0B, "9.4");
