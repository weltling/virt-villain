/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.12 requires a rep start index of zero for a simple hypercall. */
#include "tlfs/program.h"

TLFS_GUEST(TL0407)
{
    ENABLE_HYPERCALLS();
    CHECK_EQ(STATUS(hypercall(CALL_SPIN_WAIT | CALL_FAST | CALL_START(1), 1, 0)), INVALID_INPUT);
}

TLFS_PROGRAM_TEST(TL0407, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_SPIN_WAIT)

REGISTER_TLFS_TEST(TL0407, test,
                   "Rep start index without a rep count fails for a simple call",
                   TLFS_SPEC_V6_0B, "3.12");
