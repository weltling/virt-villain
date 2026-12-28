/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.7.2 passes the input of a fast call in XMM registers. */
#include "tlfs/program.h"

TLFS_GUEST(TL0483)
{
    const uint64_t control = CALL_IPI_EX | CALL_FAST | CALL_VARIABLE(1);
    volatile uint64_t block[14];
    uint32_t fault;
    apic_enable();
    ENABLE_HYPERCALLS();
    for (unsigned i = 0; i < 14; ++i)
        block[i] = 0;
    block[0] = 0x0f;
    block[2] = 1;
    block[3] = 1;
    CHECK_EQ(STATUS(hypercall_xmm(state, control, block, &fault)), INVALID_PARAMETER);
    CHECK_EQ(fault, 0);
    block[0] = 0x100;
    CHECK_EQ(STATUS(hypercall_xmm(state, control, block, &fault)), INVALID_PARAMETER);
    CHECK_EQ(fault, 0);
    EXPECT_QUIET();
}

TLFS_PROGRAM_TEST(TL0483, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_CLUSTER_IPI | TLFS_CALL_EX_MASKS,
                  .features = TLFS_FEATURE_XMM_INPUT)

REGISTER_TLFS_TEST(TL0483, test,
                   "Ex form through XMM registers rejects invalid vectors",
                   TLFS_SPEC_V6_0B, "3.7.2");
