/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 requires that other VPs see the new mapping once a flush has returned. */
#include "tlfs/program.h"

TLFS_GUEST(TL0569)
{
    enum { ROUNDS = 3000 };
    /* The 2 MiB page at 8 MiB maps the first guest RAM. A split replaces one 4 KiB page. */
    const uint64_t large = 0x800000, address = large + PAGE(0), table = PAGE(8);
    const uint64_t entry = TLFS_STATE_BASE + 2 * TLFS_STATE_PAGE + 8 * (large >> 21);
    if (vp == 0) {
        ENABLE_HYPERCALLS();
        store(table + 8 * (PAGE(0) >> 12), PAGE(1) | PTE_RW);
        store(entry, PTE_LARGE | PTE_RW);
    }
    SYNC();
    if (vp == 0) {
        for (uint64_t round = 1; round <= ROUNDS; ++round) {
            store(PAGE(round & 1), round);
            store(entry, round & 1 ? table | PTE_RW : PTE_LARGE | PTE_RW);
            CHECK_EQ(STATUS(flush_space(vp, read_cr3(), 0, 3)), 0);
            SHARED[0] = round;
        }
    } else {
        while (SHARED[0] < ROUNDS) {
            uint64_t round = SHARED[0];
            CHECK_GE(load(address), round);
        }
    }
}

TLFS_PROGRAM_TEST(TL0569, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0569, test,
                   "Large page split and merge in a loop never shows a stale page",
                   TLFS_SPEC_V6_0B, "9.4");
