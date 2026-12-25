/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.7.2.1 raises #UD for XMM fast input that is not advertised. */
#include "tlfs/program.h"

TLFS_GUEST(TL0165)
{
    volatile uint64_t block[14];
    uint32_t fault;
    ENABLE_HYPERCALLS();
    for (unsigned i = 0; i < 14; ++i)
        block[i] = 0;
    block[0] = read_cr3();
    block[2] = 1;
    hypercall_xmm(state, CALL_FLUSH_SPACE | CALL_FAST, block, &fault);
    CHECK_FAULT(fault, VECTOR_UD);
}

TLFS_PROGRAM_TEST(TL0165, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH,
                  .withheld_features = TLFS_FEATURE_XMM_INPUT)

REGISTER_TLFS_TEST(TL0165, test, "XMM fast input raises #UD when the feature is not advertised",
                   TLFS_SPEC_V6_0B, "3.7.2.1");
