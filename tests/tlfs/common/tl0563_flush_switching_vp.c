/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 requires that other VPs see the new mapping once a flush has returned. */
#include "tlfs/program.h"

TLFS_GUEST(TL0563)
{
    enum { ROUNDS = 3000 };
    if (vp == 0) {
        ENABLE_HYPERCALLS();
        map(0, PAGE(0) | PTE_RW | PTE_GLOBAL);
    }
    uint64_t own = read_cr3(), other = vp ? build_space(4) : 0;
    SYNC();
    if (vp == 0) {
        for (uint64_t round = 1; round <= ROUNDS; ++round) {
            uint64_t page = PAGE(round & 3);
            /* Every mapping leads to the number of its round. */
            store(page, round);
            map(0, page | PTE_RW | PTE_GLOBAL);
            CHECK_EQ(STATUS(flush_space(vp, read_cr3(), 0, 3)), 0);
            SHARED[0] = round;
        }
    } else {
        while (SHARED[0] < ROUNDS) {
            uint64_t round = SHARED[0];
            /* The entry is global, so the switch does not remove it. */
            write_cr3(other);
            write_cr3(own);
            CHECK_GE(load(WINDOW(0)), round);
        }
    }
}

TLFS_PROGRAM_TEST(TL0563, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0563, test,
                   "Flush against a VP that switches address spaces keeps mappings correct",
                   TLFS_SPEC_V6_0B, "9.4");
