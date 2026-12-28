/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 processes every element of the list, independent of its length. */
#include "tlfs/program.h"

TLFS_GUEST(TL0365)
{
    ENABLE_HYPERCALLS();
    store(PAGE(0), MARK(0));
    store(PAGE(1), MARK(1));
    for (unsigned round = 0; round < 4; ++round) {
        unsigned count = round == 0 ? 1 : 14 + round;
        for (unsigned i = 0; i < count; ++i) {
            map(i, PAGE(0) | PTE_RW);
            invlpg(WINDOW(i));
            CHECK_EQ(load(WINDOW(i)), MARK(0));
            map(i, PAGE(1) | PTE_RW);
            flush_entry(vp, i, WINDOW(i));
        }
        uint64_t result = flush_list(vp, read_cr3(), 0, 1, count);
        CHECK_EQ(STATUS(result), 0);
        CHECK_EQ(REPS(result), count);
        for (unsigned i = 0; i < count; ++i)
            CHECK_EQ(load(WINDOW(i)), MARK(1));
    }
}

TLFS_PROGRAM_TEST(TL0365, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0365, test,
                   "List of 1, 15, 16 and 17 entries flushes every page",
                   TLFS_SPEC_V6_0B, "9.4");
