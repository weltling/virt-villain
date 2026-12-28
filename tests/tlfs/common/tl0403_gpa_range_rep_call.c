/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.12 requires an input GPA within the bounds of the GPA space. */
#include "tlfs/program.h"

TLFS_GUEST(TL0403)
{
    ENABLE_HYPERCALLS();
    CHECK_EQ(STATUS(hypercall(CALL_FLUSH_LIST | CALL_REPS(1), GPA_LIMIT, 0)), INVALID_ALIGNMENT);
}

TLFS_PROGRAM_TEST(TL0403, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0403, test,
                   "Input GPA beyond the GPA space fails for a rep call",
                   TLFS_SPEC_V6_0B, "3.12");
