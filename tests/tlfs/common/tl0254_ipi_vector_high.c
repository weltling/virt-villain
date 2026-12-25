/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.5 rejects vectors above 0xFF. */
#include "tlfs/program.h"

TLFS_GUEST(TL0254)
{
    ENABLE_HYPERCALLS();
    apic_enable();
    CHECK_EQ(STATUS(cluster_ipi(0x100, 1)), INVALID_PARAMETER);
    CHECK_EQ(STATUS(cluster_ipi(UINT32_MAX, 1)), INVALID_PARAMETER);
    EXPECT_QUIET();
}

TLFS_PROGRAM_TEST(TL0254, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_CLUSTER_IPI)

REGISTER_TLFS_TEST(TL0254, test, "Vectors above 0xFF give INVALID_PARAMETER",
                   TLFS_SPEC_V6_0B, "10.5");
