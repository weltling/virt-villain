/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 3.7 counts the rep start index from the first element after the variable
 * header.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0394)
{
    ENABLE_HYPERCALLS();
    flush_input_ex(vp, 0, SET_SPARSE, 1, 1);
    store(INPUT(vp) + 40, WINDOW(1));
    store(INPUT(vp) + 48, WINDOW(0));
    const uint64_t control = CALL_FLUSH_LIST_EX | CALL_VARIABLE(1) | CALL_REPS(2) | CALL_START(1);
    CHECK_LOCAL_REMAP(hypercall(control, INPUT(vp), 0));
}

TLFS_PROGRAM_TEST(TL0394, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH | TLFS_CALL_EX_MASKS)

REGISTER_TLFS_TEST(TL0394, test,
                   "Rep start index is applied after a variable header",
                   TLFS_SPEC_V6_0B, "3.7");
