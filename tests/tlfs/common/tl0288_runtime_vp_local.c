/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.9 tracks the time of each VP separately. */
#include "tlfs/program.h"

TLFS_GUEST(TL0288)
{
    synic_enable(PAGE(vp));
    wrmsr(MSR_SINT(1), VECTOR_A);
    SYNC();
    uint64_t runtime = rdmsr(MSR_VP_RUNTIME), start = rdmsr(MSR_CLOCK);
    if (vp == 1) {
        timer_start(0, 1, 200 * MS);
        while (!state->interrupts)
            halt();
    } else {
        WAIT_CLOCK(start + 200 * MS);
    }
    SHARED[vp] = rdmsr(MSR_VP_RUNTIME) - runtime;
    SYNC();
    CHECK_LT(SHARED[1], SHARED[0] / 2);
}

TLFS_PROGRAM_TEST(TL0288, .vps = 2, .privileges = SYNIC_TIMERS | TLFS_ACCESS_VP_RUNTIME)

REGISTER_TLFS_TEST(TL0288, test, "VP runtime is separate for each VP",
                   TLFS_SPEC_V6_0B, "7.9");
