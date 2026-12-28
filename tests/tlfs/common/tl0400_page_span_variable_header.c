/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.12 forbids input that crosses a page. */
#include "tlfs/program.h"

TLFS_GUEST(TL0400)
{
    ENABLE_HYPERCALLS();
    flush_input_ex(vp, 0, SET_SPARSE, 1, 1);
    for (unsigned i = 0; i < 5; ++i)
        store(PAGE(3) - 32 + 8 * i, load(INPUT(vp) + 8 * i));
    CHECK_EQ(STATUS(hypercall(CALL_FLUSH_SPACE_EX | CALL_VARIABLE(1), PAGE(3) - 32, 0)),
             INVALID_ALIGNMENT);
}

TLFS_PROGRAM_TEST(TL0400, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH | TLFS_CALL_EX_MASKS)

REGISTER_TLFS_TEST(TL0400, test,
                   "Variable header that crosses a page fails",
                   TLFS_SPEC_V6_0B, "3.12");
