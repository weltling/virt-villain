/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.8.7.4 allows a bank without VPs in a sparse set. */
#include "tlfs/program.h"

TLFS_GUEST(TL0112)
{
    if (vp == 0)
        ENABLE_HYPERCALLS();
    if (vp == 0) {
        flush_input_ex(vp, 0, SET_SPARSE, 3, 2);
        store(INPUT(vp) + 40, 0);
    }
    CHECK_REMOTE_REMAP(flush_space_ex(vp, 2));
}

TLFS_PROGRAM_TEST(TL0112, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH | TLFS_CALL_EX_MASKS)

REGISTER_TLFS_TEST(TL0112, test, "Sparse set with an empty bank flushes the VP in the other bank",
                   TLFS_SPEC_V6_0B, "7.8.7.4");
