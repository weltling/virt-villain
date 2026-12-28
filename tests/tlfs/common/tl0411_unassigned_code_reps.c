/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.12 rejects a hypercall code that is not recognized. */
#include "tlfs/program.h"

TLFS_GUEST(TL0411)
{
    enum { CALL_UNASSIGNED = 0x0005 };
    ENABLE_HYPERCALLS();
    CHECK_EQ(STATUS(hypercall(CALL_UNASSIGNED | CALL_REPS(1), INPUT(vp), 0)), INVALID_CODE);
}

TLFS_PROGRAM_TEST(TL0411, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0411, test,
                   "Unassigned code fails with a rep count set",
                   TLFS_SPEC_V6_0B, "3.12");
