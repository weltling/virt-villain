/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.9 counts only time that a VP consumes on a processor. */
#include "tlfs/program.h"

TLFS_GUEST(TL0287)
{
    SETUP_SINT1();
    timer_start(0, 1, 200 * MS);
    uint64_t start = rdmsr(MSR_CLOCK), runtime = rdmsr(MSR_VP_RUNTIME);
    while (!state->interrupts)
        halt();
    runtime = rdmsr(MSR_VP_RUNTIME) - runtime;
    CHECK_LT(runtime, (rdmsr(MSR_CLOCK) - start) / 2);
}

TLFS_PROGRAM_TEST(TL0287, .privileges = SYNIC_TIMERS | TLFS_ACCESS_VP_RUNTIME)

REGISTER_TLFS_TEST(TL0287, test, "VP runtime does not count the time a VP is halted",
                   TLFS_SPEC_V6_0B, "7.9");
