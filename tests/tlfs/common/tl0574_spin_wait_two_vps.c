/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 14.5 is a hint, after which the VP continues. */
#include "tlfs/program.h"

TLFS_GUEST(TL0574)
{
    if (vp == 0)
        ENABLE_HYPERCALLS();
    SYNC();
    for (uint64_t i = 0; i < 2000; ++i)
        CHECK_EQ(STATUS(hypercall(CALL_SPIN_WAIT | CALL_FAST, i, 0)), 0);
    SYNC();
}

TLFS_PROGRAM_TEST(TL0574, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_SPIN_WAIT)

REGISTER_TLFS_TEST(TL0574, test,
                   "Spin wait notifications from both VPs keep both VPs running",
                   TLFS_SPEC_V6_0B, "14.5");
