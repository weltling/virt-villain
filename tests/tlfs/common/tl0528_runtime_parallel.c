/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.9 counts the time that the VP has run in 100 ns units. */
#include "tlfs/program.h"

TLFS_GUEST(TL0528)
{
    SYNC();
    uint64_t start = rdmsr(MSR_CLOCK), runtime = rdmsr(MSR_VP_RUNTIME);
    WAIT_CLOCK(start + 200 * MS);
    /* Leave room for time in which the host ran something else. */
    CHECK_GE(rdmsr(MSR_VP_RUNTIME) - runtime, 50 * MS);
    SYNC();
}

TLFS_PROGRAM_TEST(TL0528, .vps = 2, .privileges = TLFS_ACCESS_CLOCK | TLFS_ACCESS_VP_RUNTIME)

REGISTER_TLFS_TEST(TL0528, test,
                   "VP runtime of both busy VPs grows together",
                   TLFS_SPEC_V6_0B, "7.9");
