/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 requires a flush to remove write access that VP1 has cached. */
#include "tlfs/program.h"

TLFS_GUEST(TL0082)
{
    if (vp == 0) {
        ENABLE_HYPERCALLS();
        store(PAGE(0), MARK(0));
        map(0, PAGE(0) | PTE_RW);
    }
    SYNC();
    if (vp == 1)
        store(WINDOW(0), MARK(1));
    SYNC();
    if (vp == 0) {
        map(0, PAGE(0) | PTE_PRESENT);
        CHECK_EQ(STATUS(flush_space(vp, read_cr3(), 0, 2)), 0);
    }
    SYNC();
    if (vp == 1)
        CHECK_FAULT(try_store(state, WINDOW(0), MARK(2)), VECTOR_PF);
    SYNC();
    if (vp == 0)
        CHECK_NE(load(PAGE(0)), MARK(2));
}

TLFS_PROGRAM_TEST(TL0082, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0082, test,
                   "Write on VP1 raises #PF after VP0 makes the page read only and flushes VP1",
                   TLFS_SPEC_V6_0B, "9.4");
