/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.8.7 describes the target set of the Ex form with a sparse processor set. */
#include "tlfs/program.h"

TLFS_GUEST(TL0481)
{
    apic_enable();
    if (vp == 0)
        ENABLE_HYPERCALLS();
    SYNC();
    if (vp == 0) {
        ipi_input_ex(vp, VECTOR_A, SET_ALL, 0, 0);
        CHECK_EQ(STATUS(cluster_ipi_ex(vp, 0)), 0);
    }
    SYNC();
    EXPECT_INTERRUPTS(1);
}

TLFS_PROGRAM_TEST(TL0481, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_CLUSTER_IPI | TLFS_CALL_EX_MASKS)

REGISTER_TLFS_TEST(TL0481, test,
                   "Ex form with format all ignores the bank mask",
                   TLFS_SPEC_V6_0B, "7.8.7");
