/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 requires the flush only for the given address space. */
#include "tlfs/program.h"

TLFS_GUEST(TL0355)
{
    if (vp == 0) {
        ENABLE_HYPERCALLS();
        build_space(8);
        store(PAGE(0), MARK(0));
        map(0, PAGE(0) | PTE_RW);
    }
    SYNC();
    CHECK_EQ(load(WINDOW(0)), MARK(0));
    SYNC();
    if (vp == 0)
        CHECK_EQ(STATUS(flush_space(vp, PAGE(8), 0, 3)), 0);
    SYNC();
    CHECK_EQ(load(WINDOW(0)), MARK(0));
}

TLFS_PROGRAM_TEST(TL0355, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0355, test,
                   "Flush of an unused address space leaves the running VP correct",
                   TLFS_SPEC_V6_0B, "9.4");
