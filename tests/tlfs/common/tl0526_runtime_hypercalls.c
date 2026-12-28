/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.9 counts the time that the VP has run in 100 ns units. */
#include "tlfs/program.h"

TLFS_GUEST(TL0526)
{
    enum { LAST = (TLFS_STATE_PAGE - 24) / 8 - 1 };
    ENABLE_HYPERCALLS();
    for (unsigned i = 0; i <= LAST; ++i)
        flush_entry(vp, i, WINDOW(i));
    uint64_t start = rdmsr(MSR_CLOCK), runtime = rdmsr(MSR_VP_RUNTIME);
    while (rdmsr(MSR_CLOCK) - start < 200 * MS)
        CHECK_EQ(STATUS(flush_list(vp, read_cr3(), 0, 1, LAST + 1)), 0);
    /* Leave room for time in which the host ran something else. */
    CHECK_GE(rdmsr(MSR_VP_RUNTIME) - runtime, 50 * MS);
}

TLFS_PROGRAM_TEST(TL0526,
                  .privileges = TLFS_ACCESS_CLOCK | TLFS_ACCESS_VP_RUNTIME |
                                TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0526, test,
                   "VP runtime counts time spent in hypercalls",
                   TLFS_SPEC_V6_0B, "7.9");
