/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.5 rejects vectors outside of 0x10 to 0xFF. */
#include "tlfs/program.h"

TLFS_GUEST(TL0255)
{
    ENABLE_HYPERCALLS();
    apic_enable();
    ipi_input_ex(vp, 0x0f, SET_SPARSE, 1, 1);
    CHECK_EQ(STATUS(cluster_ipi_ex(vp, 1)), INVALID_PARAMETER);
    ipi_input_ex(vp, 0x100, SET_SPARSE, 1, 1);
    CHECK_EQ(STATUS(cluster_ipi_ex(vp, 1)), INVALID_PARAMETER);
    EXPECT_QUIET();
}

TLFS_PROGRAM_TEST(TL0255, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_CLUSTER_IPI | TLFS_CALL_EX_MASKS)

REGISTER_TLFS_TEST(TL0255, test, "VP set IPI rejects vectors below 0x10 and above 0xFF",
                   TLFS_SPEC_V6_0B, "10.5");
