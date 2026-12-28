/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.5 lets the caller name the target VTL. */
#include "tlfs/program.h"

TLFS_GUEST(TL0478)
{
    apic_enable();
    ENABLE_HYPERCALLS();
    /* Bit 4 of the VTL field states that the field is valid. */
    enum { USE_TARGET_VTL = 0x10 };
    CHECK_EQ(STATUS(cluster_ipi(VECTOR_A | (uint64_t)USE_TARGET_VTL << 32, 1)), 0);
    EXPECT_INTERRUPTS(1);
}

TLFS_PROGRAM_TEST(TL0478, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_CLUSTER_IPI)

REGISTER_TLFS_TEST(TL0478, test,
                   "IPI accepts an explicit target VTL of zero",
                   TLFS_SPEC_V6_0B, "10.5");
