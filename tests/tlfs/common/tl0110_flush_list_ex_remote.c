/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 applies the flush to the VPs in the processor set. */
#include "tlfs/program.h"

TLFS_GUEST(TL0110)
{
    if (vp == 0)
        ENABLE_HYPERCALLS();
    if (vp == 0) {
        flush_input_ex(vp, 0, SET_SPARSE, 1, 2);
        store(INPUT(vp) + 40, WINDOW(0));
    }
    CHECK_REMOTE_REMAP(flush_list_ex(vp, 1, 1));
}

TLFS_PROGRAM_TEST(TL0110, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH | TLFS_CALL_EX_MASKS)

REGISTER_TLFS_TEST(TL0110, test,
                   "Sparse set address list flush takes effect on VP1 only listed in bank 0",
                   TLFS_SPEC_V6_0B, "9.4");
