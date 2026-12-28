/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.7 lets the hypervisor reject a variable header of the wrong size. */
#include "tlfs/program.h"

TLFS_GUEST(TL0482)
{
    apic_enable();
    ENABLE_HYPERCALLS();
    ipi_input_ex(vp, VECTOR_A, SET_SPARSE, 1, 1);
    /* One bank is valid and the header has room for none. */
    CHECK_NE(STATUS(cluster_ipi_ex(vp, 0)), 0);
    EXPECT_QUIET();
}

TLFS_PROGRAM_TEST(TL0482, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_CLUSTER_IPI | TLFS_CALL_EX_MASKS)

REGISTER_TLFS_TEST(TL0482, test,
                   "Ex form without a variable header for its valid bank fails",
                   TLFS_SPEC_V6_0B, "3.7");
