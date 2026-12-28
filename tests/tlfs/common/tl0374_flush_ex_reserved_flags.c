/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 requires the reserved flush flags to be zero. */
#include "tlfs/program.h"

TLFS_GUEST(TL0374)
{
    ENABLE_HYPERCALLS();
    for (unsigned bit = 4; bit < 32; ++bit) {
        flush_input_ex(vp, UINT64_C(1) << bit, SET_SPARSE, 1, 1);
        CHECK_EQ(STATUS(flush_space_ex(vp, 1)), INVALID_PARAMETER);
    }
}

TLFS_PROGRAM_TEST(TL0374, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH | TLFS_CALL_EX_MASKS)

REGISTER_TLFS_TEST(TL0374, test,
                   "Ex flush rejects reserved flags",
                   TLFS_SPEC_V6_0B, "9.4");
