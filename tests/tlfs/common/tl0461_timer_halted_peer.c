/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.1 signals a timer of a halted VP while another VP runs. */
#include "tlfs/program.h"

TLFS_GUEST(TL0461)
{
    synic_enable(PAGE(vp));
    wrmsr(MSR_SINT(1), VECTOR_A);
    SYNC();
    if (vp == 1) {
        uint64_t deadline = timer_start(0, 1, 50 * MS);
        while (!state->interrupts)
            halt();
        CHECK_GE(rdmsr(MSR_CLOCK), deadline);
        SHARED[0] = 1;
    } else {
        WAIT(SHARED[0]);
        CHECK_EQ(state->interrupts, 0);
    }
}

TLFS_PROGRAM_TEST(TL0461, .vps = 2, .privileges = SYNIC_TIMERS)

REGISTER_TLFS_TEST(TL0461, test,
                   "Timer on a halted VP expires while the other VP is busy",
                   TLFS_SPEC_V6_0B, "12.1");
