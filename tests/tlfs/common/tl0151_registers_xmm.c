/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.9 keeps XMM0 to XMM5 unchanged without fast hypercall output. */
#include "tlfs/program.h"

TLFS_GUEST(TL0151)
{
    volatile uint64_t block[14];
    uint32_t fault;
    ENABLE_HYPERCALLS();
    flush_input(vp, read_cr3(), 0, 1);
    for (unsigned call = 0; call < 2; ++call) {
        for (unsigned i = 2; i < 14; ++i)
            block[i] = MARK(i);
        block[0] = call ? 1 : INPUT(vp);
        block[1] = 0;
        uint64_t control = call ? CALL_SPIN_WAIT | CALL_FAST : CALL_FLUSH_SPACE;
        CHECK_EQ(STATUS(hypercall_xmm(state, control, block, &fault)), 0);
        CHECK_EQ(fault, 0);
        for (unsigned i = 2; i < 14; ++i)
            CHECK_EQ(block[i], MARK(i));
    }
}

TLFS_PROGRAM_TEST(TL0151, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH | TLFS_CALL_SPIN_WAIT)

REGISTER_TLFS_TEST(TL0151, test, "Fast and memory based hypercalls leave XMM0 to XMM5 unchanged",
                   TLFS_SPEC_V6_0B, "3.9");
