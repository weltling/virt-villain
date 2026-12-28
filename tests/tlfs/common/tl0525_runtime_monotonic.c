/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.9 counts the time that the VP has run in 100 ns units. */
#include "tlfs/program.h"

TLFS_GUEST(TL0525)
{
    uint64_t last = rdmsr(MSR_VP_RUNTIME), first = last;
    for (unsigned i = 0; i < 20000; ++i) {
        uint64_t now = rdmsr(MSR_VP_RUNTIME);
        CHECK_GE(now, last);
        last = now;
    }
    CHECK_GT(last, first);
}

TLFS_PROGRAM_TEST(TL0525, .privileges = TLFS_ACCESS_CLOCK | TLFS_ACCESS_VP_RUNTIME)

REGISTER_TLFS_TEST(TL0525, test,
                   "VP runtime never goes backward",
                   TLFS_SPEC_V6_0B, "7.9");
