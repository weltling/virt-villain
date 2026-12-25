/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.7.2 passes an input block of up to 112 bytes in RDX, R8 and XMM0 to XMM5. */
#include "tlfs/program.h"

TLFS_GUEST(TL0161)
{
    volatile uint64_t block[14];
    uint32_t fault;
    ENABLE_HYPERCALLS();
    for (unsigned i = 0; i < 14; ++i)
        block[i] = 0;
    block[0] = read_cr3();
    block[1] = 0;
    block[2] = 1;
    CHECK_LOCAL_REMAP(hypercall_xmm(state, CALL_FLUSH_SPACE | CALL_FAST, block, &fault));
    CHECK_EQ(fault, 0);
}

TLFS_PROGRAM_TEST(TL0161, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH,
                  .features = TLFS_FEATURE_XMM_INPUT)

REGISTER_TLFS_TEST(TL0161, test, "XMM fast input runs an address space flush",
                   TLFS_SPEC_V6_0B, "3.7.2");
