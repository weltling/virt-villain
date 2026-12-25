/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.9 counts the time that a VP consumes in units of 100 ns. */
#include "tlfs/program.h"

TLFS_GUEST(TL0286)
{
    uint64_t start = rdmsr(MSR_CLOCK), runtime = rdmsr(MSR_VP_RUNTIME);
    WAIT_CLOCK(start + 100 * MS);
    runtime = rdmsr(MSR_VP_RUNTIME) - runtime;
    uint64_t time = rdmsr(MSR_CLOCK) - start;
    /* The scheduler clock of the hypervisor may differ from the counter by one percent. */
    CHECK_LE(runtime, time + time / 100);
}

TLFS_PROGRAM_TEST(TL0286, .privileges = TLFS_ACCESS_CLOCK | TLFS_ACCESS_VP_RUNTIME)

REGISTER_TLFS_TEST(TL0286, test, "VP runtime does not grow faster than the reference counter",
                   TLFS_SPEC_V6_0B, "7.9");
