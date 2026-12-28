/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.8.1 returns output in the registers that follow the input block. */
#include "tlfs/program.h"

TLFS_GUEST(TL0166)
{
    volatile uint64_t block[14];
    uint32_t fault;
    ENABLE_HYPERCALLS();
    for (unsigned i = 0; i < 14; ++i)
        block[i] = 0;
    /* The header and two names take 24 bytes, so the output starts in XMM1. */
    block[0] = PARTITION_SELF;
    block[1] = VP_SELF;
    block[2] = REG_CR3 | (uint64_t)REG_EFER << 32;
    uint64_t result = hypercall_xmm(state, CALL_GET_REGISTERS | CALL_FAST | CALL_REPS(2), block,
                                    &fault);
    CHECK_EQ(fault, 0);
    NEED_CALL(result);
    CHECK_EQ(STATUS(result), 0);
    CHECK_EQ(REPS(result), 2);
    CHECK_EQ(block[4], read_cr3());
    CHECK_EQ(block[6], rdmsr(MSR_EFER));
}

TLFS_PROGRAM_TEST(TL0166, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_VP_REGISTERS,
                  .features = TLFS_FEATURE_XMM_INPUT | TLFS_FEATURE_XMM_OUTPUT)

REGISTER_TLFS_TEST(TL0166, test,
                   "XMM fast output returns register values that match the memory based call",
                   TLFS_SPEC_V6_0B, "3.8.1");
