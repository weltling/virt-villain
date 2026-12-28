/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 requires that other VPs see the new mapping once a flush has returned. */
#include "tlfs/program.h"

TLFS_GUEST(TL0566)
{
    enum { ROUNDS = 3000 };
    if (vp == 0) {
        ENABLE_HYPERCALLS();
        map(0, PAGE(0) | PTE_RW);
    }
    SYNC();
    if (vp == 0) {
        for (uint64_t round = 1; round <= ROUNDS; ++round) {
            uint64_t page = PAGE(round & 3);
            /* Every mapping leads to the number of its round. */
            store(page, round);
            map(0, page | PTE_RW);
            flush_input_ex(vp, 0, SET_SPARSE, 1, 3);
            store(INPUT(vp) + 40, WINDOW(0));
            CHECK_EQ(STATUS(flush_list_ex(vp, 1, 1)), 0);
            SHARED[0] = round;
        }
    } else {
        while (SHARED[0] < ROUNDS) {
            uint64_t round = SHARED[0];
            CHECK_GE(load(WINDOW(0)), round);
        }
    }
}

TLFS_PROGRAM_TEST(TL0566, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH | TLFS_CALL_EX_MASKS)

REGISTER_TLFS_TEST(TL0566, test,
                   "Ex list flush in a loop never shows a stale page",
                   TLFS_SPEC_V6_0B, "9.4");
