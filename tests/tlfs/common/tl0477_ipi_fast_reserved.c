/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 10.5 describes an interrupt that the call sends to the APICs of the selected
 * VPs.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0477)
{
    apic_enable();
    ENABLE_HYPERCALLS();
    for (unsigned byte = 5; byte < 8; ++byte)
        CHECK_EQ(STATUS(cluster_ipi(VECTOR_A | UINT64_C(1) << 8 * byte, 1)), INVALID_PARAMETER);
    EXPECT_QUIET();
}

TLFS_PROGRAM_TEST(TL0477, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_CLUSTER_IPI)

REGISTER_TLFS_TEST(TL0477, test,
                   "Fast IPI rejects nonzero reserved bytes",
                   TLFS_SPEC_V6_0B, "10.5");
