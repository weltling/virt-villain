/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 applies the flush to every VP for the all VPs set format. */
#include "tlfs/program.h"

TLFS_GUEST(TL0111)
{
    if (vp == 0) {
        ENABLE_HYPERCALLS();
        flush_input_ex(vp, 0, SET_ALL, 0, 0);
        store(INPUT(vp) + 32, WINDOW(0));
    }
    CHECK_REMOTE_REMAP(flush_space_ex(vp, 0));
    CHECK_REMOTE_REMAP(flush_list_ex(vp, 0, 1));
}

TLFS_PROGRAM_TEST(TL0111, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH | TLFS_CALL_EX_MASKS)

REGISTER_TLFS_TEST(TL0111, test, "All VPs set format flushes VP1 for both Ex calls",
                   TLFS_SPEC_V6_0B, "9.4");
