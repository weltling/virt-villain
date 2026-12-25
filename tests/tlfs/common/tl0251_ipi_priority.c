/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 10.2 keeps the local APIC compatible with the architecture, which orders
 * interrupts by vector.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0251)
{
    ENABLE_HYPERCALLS();
    apic_enable();
    CHECK_EQ(STATUS(cluster_ipi(VECTOR_A, 1)), 0);
    CHECK_EQ(STATUS(cluster_ipi(VECTOR_C, 1)), 0);
    CHECK_EQ(STATUS(cluster_ipi(VECTOR_B, 1)), 0);
    WAIT(apic_pending(VECTOR_A) && apic_pending(VECTOR_B) && apic_pending(VECTOR_C));
    EXPECT_INTERRUPTS(3);
    CHECK_EQ(state->vectors[0], VECTOR_C);
    CHECK_EQ(state->vectors[1], VECTOR_B);
    CHECK_EQ(state->vectors[2], VECTOR_A);
}

TLFS_PROGRAM_TEST(TL0251, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_CLUSTER_IPI)

REGISTER_TLFS_TEST(TL0251, test, "Two pending IPIs are delivered in priority order",
                   TLFS_SPEC_V6_0B, "10.2");
