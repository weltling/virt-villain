/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 7.10 starts a VP with the given instruction pointer, stack pointer and flags.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0289)
{
    if (vp == 0) {
        ENABLE_HYPERCALLS();
        start_input(vp);
        store(INPUT(vp) + START_RSP, TLFS_PROGRAM_STACK1 + 0x808);
        store(INPUT(vp) + START_RFLAGS, 0x8c7);
        CHECK_EQ(STATUS(start_vp1(vp)), 0);
    } else {
        /* The program entry recorded RSP and RFLAGS. */
        CHECK_EQ(state->dump[0], TLFS_PROGRAM_STACK1 + 0x808);
        CHECK_EQ(state->dump[1], 0x8c7);
    }
    SYNC();
}

TLFS_PROGRAM_TEST(TL0289, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_START_VP, .startup = true)

REGISTER_TLFS_TEST(TL0289, test,
                   "HvStartVirtualProcessor starts VP1 at the given RIP, RSP and RFLAGS",
                   TLFS_SPEC_V6_0B, "7.10");
