/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.8.7 describes the target set of the Ex form with a sparse processor set. */
#include "tlfs/program.h"

TLFS_GUEST(TL0480)
{
    apic_enable();
    if (vp == 0)
        ENABLE_HYPERCALLS();
    SYNC();
    if (vp == 0) {
        /* The only bank names VP 64, which does not exist. */
        ipi_input_ex(vp, VECTOR_A, SET_SPARSE, 2, 1);
        cluster_ipi_ex(vp, 1);
    }
    SYNC();
    EXPECT_QUIET();
    CHECK_EQ(state->interrupts, 0);
}

TLFS_PROGRAM_TEST(TL0480, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_CLUSTER_IPI | TLFS_CALL_EX_MASKS)

REGISTER_TLFS_TEST(TL0480, test,
                   "Ex form with bank 1 only reaches nobody",
                   TLFS_SPEC_V6_0B, "7.8.7");
