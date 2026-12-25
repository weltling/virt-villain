/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 requires a flush to remove user access that VP1 has cached. */
#include "tlfs/program.h"

TLFS_GUEST(TL0085)
{
    if (vp == 0) {
        ENABLE_HYPERCALLS();
        store(PAGE(0), MARK(0));
        map(0, PAGE(0) | PTE_RW | PTE_USER);
    }
    SYNC();
    if (vp == 1)
        CHECK_EQ(TRY_USER(state, "mov (%%rax), %%rax", WINDOW(0)), 0);
    SYNC();
    if (vp == 0) {
        map(0, PAGE(0) | PTE_RW);
        CHECK_EQ(STATUS(flush_space(vp, read_cr3(), 0, 2)), 0);
    }
    SYNC();
    if (vp == 1)
        CHECK_FAULT(TRY_USER(state, "mov (%%rax), %%rax", WINDOW(0)), VECTOR_PF);
    SYNC();
    if (vp == 0)
        CHECK_NE(load(PAGE(0)), MARK(2));
}

TLFS_PROGRAM_TEST(TL0085, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH, .user = true)

REGISTER_TLFS_TEST(TL0085, test, "User access on VP1 raises #PF after VP0 revokes and flushes it",
                   TLFS_SPEC_V6_0B, "9.4");
