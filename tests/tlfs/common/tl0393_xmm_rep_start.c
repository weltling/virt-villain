/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.7.2 applies the rep start index to elements in registers as well. */
#include "tlfs/program.h"

TLFS_GUEST(TL0393)
{
    volatile uint64_t block[14];
    uint32_t fault;
    ENABLE_HYPERCALLS();
    for (unsigned i = 0; i < 14; ++i)
        block[i] = 0;
    block[0] = read_cr3();
    block[2] = 1;
    block[3] = WINDOW(1);
    block[4] = WINDOW(0);
    const uint64_t control = CALL_FLUSH_LIST | CALL_FAST | CALL_REPS(2) | CALL_START(1);
    CHECK_LOCAL_REMAP(hypercall_xmm(state, control, block, &fault));
    CHECK_EQ(fault, 0);
}

TLFS_PROGRAM_TEST(TL0393, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH,
                  .features = TLFS_FEATURE_XMM_INPUT)

REGISTER_TLFS_TEST(TL0393, test,
                   "Rep start index is applied to XMM input",
                   TLFS_SPEC_V6_0B, "3.7.2");
