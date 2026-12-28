/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.12 requires an input GPA within the bounds of the GPA space. */
#include "tlfs/program.h"

TLFS_GUEST(TL0402)
{
    ENABLE_HYPERCALLS();
    CHECK_EQ(STATUS(hypercall(CALL_IPI, GPA_LIMIT, 0)), INVALID_ALIGNMENT);
}

TLFS_PROGRAM_TEST(TL0402, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_CLUSTER_IPI)

REGISTER_TLFS_TEST(TL0402, test,
                   "Input GPA beyond the GPA space fails for the cluster IPI",
                   TLFS_SPEC_V6_0B, "3.12");
