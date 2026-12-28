/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 requires that other VPs see the new mapping once a flush has returned. */
#include "tlfs/program.h"

TLFS_GUEST(TL0568)
{
    enum { ROUNDS = 1000 };
    if (vp == 0)
        ENABLE_HYPERCALLS();
    SYNC();
    if (vp == 0) {
        for (unsigned round = 0; round < ROUNDS; ++round) {
            uint64_t page = PAGE(round & 1);
            map(0, page | PTE_RW);
            SHARED[1] = 0;
            WAIT(SHARED[1]);
            map(0, 0);
            CHECK_EQ(STATUS(flush_space(vp, read_cr3(), 0, 3)), 0);
            /* The page has a new owner now. */
            fill_page(page, MARK(round));
            delay(1000);
            CHECK_PAGE(page, MARK(round));
        }
        SHARED[0] = 1;
    } else {
        for (uint64_t i = 0; !SHARED[0]; ++i) {
            uint32_t fault = try_store(state, WINDOW(0) + 8 * (i % 512), i);
            if (fault)
                CHECK_FAULT(fault, VECTOR_PF);
            else
                SHARED[1] = 1;
        }
    }
}

TLFS_PROGRAM_TEST(TL0568, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0568, test,
                   "Page reuse after a remote flush never corrupts the new owner",
                   TLFS_SPEC_V6_0B, "9.4");
