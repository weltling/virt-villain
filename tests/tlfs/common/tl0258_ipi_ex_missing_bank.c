/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 7.8.7.4 requires one bank mask for each valid bank but defines no status for
 * a missing one.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0258)
{
    apic_enable();
    if (vp == 0)
        ENABLE_HYPERCALLS();
    SYNC();
    if (vp == 0) {
        ipi_input_ex(vp, VECTOR_A, SET_SPARSE, 3, 3);
        CHECK_NE(STATUS(cluster_ipi_ex(vp, 1)), 0);
    }
    SYNC();
    EXPECT_QUIET();
    CHECK_EQ(state->interrupts, 0);
}

TLFS_PROGRAM_TEST(TL0258, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_CLUSTER_IPI | TLFS_CALL_EX_MASKS)

REGISTER_TLFS_TEST(TL0258, test, "Sparse set without all of its bank masks delivers nothing",
                   TLFS_SPEC_V6_0B, "7.8.7.4");
