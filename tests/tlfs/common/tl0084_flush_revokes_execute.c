/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 requires a flush to remove execute access that VP1 has cached. */
#include "tlfs/program.h"

TLFS_GUEST(TL0084)
{
    if (vp == 0) {
        ENABLE_HYPERCALLS();
        store(PAGE(0), 0xc3);
        map(0, PAGE(0) | PTE_RW);
    }
    SYNC();
    if (vp == 1)
        CHECK_EQ(try_call(state, WINDOW(0)), 0);
    SYNC();
    if (vp == 0) {
        map(0, PAGE(0) | PTE_RW | PTE_NX);
        CHECK_EQ(STATUS(flush_space(vp, read_cr3(), 0, 2)), 0);
    }
    SYNC();
    if (vp == 1)
        CHECK_FAULT(try_call(state, WINDOW(0)), VECTOR_PF);
    SYNC();
    if (vp == 0)
        CHECK_NE(load(PAGE(0)), MARK(2));
}

TLFS_PROGRAM_TEST(TL0084, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0084, test, "Execution on VP1 raises #PF after VP0 sets NX and flushes VP1",
                   TLFS_SPEC_V6_0B, "9.4");
