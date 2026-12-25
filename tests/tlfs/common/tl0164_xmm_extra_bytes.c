/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.7.2.2 ignores register contents beyond the end of the input block. */
#include "tlfs/program.h"

TLFS_GUEST(TL0164)
{
    volatile uint64_t block[14];
    uint32_t fault;
    ENABLE_HYPERCALLS();
    for (unsigned i = 0; i < 14; ++i)
        block[i] = MARK(i);
    block[0] = read_cr3();
    block[1] = 0;
    block[2] = 1;
    CHECK_LOCAL_REMAP(hypercall_xmm(state, CALL_FLUSH_SPACE | CALL_FAST, block, &fault));
    CHECK_EQ(fault, 0);
}

TLFS_PROGRAM_TEST(TL0164, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH,
                  .features = TLFS_FEATURE_XMM_INPUT)

REGISTER_TLFS_TEST(TL0164, test, "Bytes after the input block in XMM registers are ignored",
                   TLFS_SPEC_V6_0B, "3.7.2.2");
