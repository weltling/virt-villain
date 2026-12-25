/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.1 defines the input block of the call. */
#include "tlfs/program.h"

TLFS_GUEST(TL0249)
{
    ENABLE_HYPERCALLS();
    apic_enable();
    store(INPUT(vp), VECTOR_A);
    store(INPUT(vp) + 8, 1);
    CHECK_EQ(STATUS(hypercall(CALL_IPI, INPUT(vp), 0)), 0);
    EXPECT_INTERRUPTS(1);
    CHECK_EQ(state->vectors[0], VECTOR_A);
}

TLFS_PROGRAM_TEST(TL0249, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_CLUSTER_IPI)

REGISTER_TLFS_TEST(TL0249, test, "Memory based call form delivers the IPI",
                   TLFS_SPEC_V6_0B, "3.1");
