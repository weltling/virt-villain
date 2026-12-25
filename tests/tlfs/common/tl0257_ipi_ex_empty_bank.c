/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.8.7.4 allows a bank without VPs in a sparse set. */
#include "tlfs/program.h"

TLFS_GUEST(TL0257)
{
    apic_enable();
    if (vp == 0)
        ENABLE_HYPERCALLS();
    SYNC();
    if (vp == 0) {
        ipi_input_ex(vp, VECTOR_A, SET_SPARSE, 1, 0);
        CHECK_EQ(STATUS(cluster_ipi_ex(vp, 1)), 0);
    }
    SYNC();
    EXPECT_QUIET();
    CHECK_EQ(state->interrupts, 0);
}

TLFS_PROGRAM_TEST(TL0257, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_CLUSTER_IPI | TLFS_CALL_EX_MASKS)

REGISTER_TLFS_TEST(TL0257, test, "Sparse set with an empty bank interrupts nobody in that bank",
                   TLFS_SPEC_V6_0B, "7.8.7.4");
