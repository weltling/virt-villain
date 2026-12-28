/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 12.1 defines a partition wide reference counter with a constant rate of 100
 * ns units.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0513)
{
    if (vp == 0)
        ENABLE_HYPERCALLS();
    SYNC();
    for (unsigned i = 0; i < 5000; ++i) {
        /* Any value of the other VP was read before this one. */
        uint64_t last = SHARED[!vp], now = rdmsr(MSR_CLOCK);
        CHECK_GE(now, last);
        CHECK_GE(now, SHARED[vp]);
        SHARED[vp] = now;
        CHECK_EQ(STATUS(flush_space(vp, read_cr3(), 0, 3)), 0);
    }
    SYNC();
}

TLFS_PROGRAM_TEST(TL0513, .vps = 2, .privileges = TLFS_ACCESS_CLOCK | TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0513, test,
                   "Reference counter stays monotonic while both VPs flush",
                   TLFS_SPEC_V6_0B, "12.1");
