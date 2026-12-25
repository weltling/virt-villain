/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 accepts a list that ends with the input page and processes every entry. */
#include "tlfs/program.h"

TLFS_GUEST(TL0103)
{
    enum { LAST = (TLFS_STATE_PAGE - 24) / 8 - 1 };
    ENABLE_HYPERCALLS();
    store(PAGE(0), MARK(0));
    store(PAGE(1), MARK(1));
    for (unsigned i = 0; i <= LAST; ++i) {
        map(i, PAGE(0) | PTE_RW);
        CHECK_EQ(load(WINDOW(i)), MARK(0));
        map(i, PAGE(1) | PTE_RW);
        flush_entry(vp, i, WINDOW(i));
    }
    uint64_t result = flush_list(vp, read_cr3(), 0, 1, LAST + 1);
    CHECK_EQ(STATUS(result), 0);
    CHECK_EQ(REPS(result), LAST + 1);
    for (unsigned i = 0; i <= LAST; ++i)
        CHECK_EQ(load(WINDOW(i)), MARK(1));
}

TLFS_PROGRAM_TEST(TL0103, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0103, test, "List that fills the input page flushes every entry",
                   TLFS_SPEC_V6_0B, "9.4");
