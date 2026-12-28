/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 processes every range, including overlapping ones. */
#include "tlfs/program.h"

TLFS_GUEST(TL0363)
{
    ENABLE_HYPERCALLS();
    for (unsigned i = 0; i < 8; ++i)
        store(PAGE(i), MARK(i));
    for (unsigned i = 0; i < 4; ++i) {
        map(i, PAGE(i) | PTE_RW);
        CHECK_EQ(load(WINDOW(i)), MARK(i));
        map(i, PAGE(i + 4) | PTE_RW);
    }
    flush_entry(vp, 0, WINDOW(0) | 2);
    flush_entry(vp, 1, WINDOW(1) | 2);
    flush_entry(vp, 2, WINDOW(2) | 1);
    uint64_t result = flush_list(vp, read_cr3(), 0, 1, 3);
    CHECK_EQ(STATUS(result), 0);
    CHECK_EQ(REPS(result), 3);
    for (unsigned i = 0; i < 4; ++i)
        CHECK_EQ(load(WINDOW(i)), MARK(i + 4));
}

TLFS_PROGRAM_TEST(TL0363, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0363, test,
                   "Overlapping ranges in one list complete every rep",
                   TLFS_SPEC_V6_0B, "9.4");
