/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.7.2 passes a processor set in RDX, R8 and the XMM registers. */
#include "tlfs/program.h"

TLFS_GUEST(TL0163)
{
    volatile uint64_t block[14];
    uint32_t fault;
    ENABLE_HYPERCALLS();
    apic_enable();
    for (unsigned i = 0; i < 14; ++i)
        block[i] = 0;
    block[0] = VECTOR_A;
    block[1] = SET_SPARSE;
    block[2] = 1;
    block[3] = 1;
    CHECK_EQ(STATUS(hypercall_xmm(state, CALL_IPI_EX | CALL_FAST | CALL_VARIABLE(1), block,
                                  &fault)), 0);
    CHECK_EQ(fault, 0);
    EXPECT_INTERRUPTS(1);
    CHECK_EQ(state->vectors[0], VECTOR_A);
}

TLFS_PROGRAM_TEST(TL0163, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .features = TLFS_FEATURE_XMM_INPUT,
                  .hypercalls = TLFS_CALL_CLUSTER_IPI | TLFS_CALL_EX_MASKS)

REGISTER_TLFS_TEST(TL0163, test, "XMM fast input runs a VP set IPI",
                   TLFS_SPEC_V6_0B, "3.7.2");
