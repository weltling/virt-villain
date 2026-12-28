/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 ignores the processors in the input when HV_FLUSH_ALL_PROCESSORS is set. */
#include "tlfs/program.h"

TLFS_GUEST(TL0377)
{
    if (vp == 0) {
        ENABLE_HYPERCALLS();
        flush_input_ex(vp, FLUSH_ALL_PROCESSORS, SET_SPARSE, 1, 1);
    }
    CHECK_REMOTE_REMAP(flush_space_ex(vp, 1));
}

TLFS_PROGRAM_TEST(TL0377, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH | TLFS_CALL_EX_MASKS)

REGISTER_TLFS_TEST(TL0377, test,
                   "Ex flush with ALL_PROCESSORS ignores the set",
                   TLFS_SPEC_V6_0B, "9.4");
