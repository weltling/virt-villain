/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 10.2 keeps the local APIC compatible with the architecture, which holds
 * interrupts below the TPR.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0252)
{
    ENABLE_HYPERCALLS();
    apic_enable();
    apic_write(APIC_TPR, VECTOR_A & 0xf0);
    CHECK_EQ(STATUS(cluster_ipi(VECTOR_A, 1)), 0);
    EXPECT_QUIET();
    apic_write(APIC_TPR, 0);
    EXPECT_INTERRUPTS(1);
}

TLFS_PROGRAM_TEST(TL0252, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_CLUSTER_IPI)

REGISTER_TLFS_TEST(TL0252, test, "IPI waits until the TPR drops below its priority class",
                   TLFS_SPEC_V6_0B, "10.2");
