/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.10 starts a VP with the given segment and descriptor table registers. */
#include "tlfs/program.h"

TLFS_GUEST(TL0291)
{
    if (vp == 0) {
        ENABLE_HYPERCALLS();
        start_input(vp);
        start_segment(vp, START_FS, 0x1234000, UINT32_MAX, 0x10, 0xc093);
        CHECK_EQ(STATUS(start_vp1(vp)), 0);
    } else {
        enum { MSR_FS_BASE = (int)0xc0000100 };
        CHECK_EQ(state->dump[2], 87);
        CHECK_EQ(state->dump[3], TLFS_STATE_GDT);
        CHECK_EQ(state->dump[4], 0xfff);
        CHECK_EQ(state->dump[5], TLFS_STATE_IDT);
        CHECK_EQ(state->dump[6], 0x08);
        for (unsigned i = 7; i < 10; ++i)
            CHECK_EQ(state->dump[i], 0x10);
        CHECK_EQ(rdmsr((uint32_t)MSR_FS_BASE), 0x1234000);
    }
    SYNC();
}

TLFS_PROGRAM_TEST(TL0291, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_START_VP, .startup = true)

REGISTER_TLFS_TEST(TL0291, test, "Started VP has the given segment and descriptor table registers",
                   TLFS_SPEC_V6_0B, "7.10");
