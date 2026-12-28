/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 3.7.2 passes an input block of up to 112 bytes in RDX, R8 and the XMM
 * registers.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0380)
{
    volatile uint64_t block[14];
    uint32_t fault;
    ENABLE_HYPERCALLS();
    for (unsigned i = 0; i < 14; ++i)
        block[i] = 0;
    block[0] = read_cr3();
    block[3] = 3;
    block[4] = 1;
    block[5] = 0;
    block[6] = WINDOW(1);
    block[7] = WINDOW(0);
    const uint64_t control = CALL_FLUSH_LIST_EX | CALL_FAST | CALL_VARIABLE(2) |
                             CALL_REPS(2);
    CHECK_LOCAL_REMAP(hypercall_xmm(state, control, block, &fault));
    CHECK_EQ(fault, 0);
}

TLFS_PROGRAM_TEST(TL0380, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH | TLFS_CALL_EX_MASKS,
                  .features = TLFS_FEATURE_XMM_INPUT)

REGISTER_TLFS_TEST(TL0380, test,
                   "HvFlushVirtualAddressListEx takes two banks and entries in XMM registers",
                   TLFS_SPEC_V6_0B, "3.7.2");
