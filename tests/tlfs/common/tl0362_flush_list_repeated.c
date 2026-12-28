/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 processes every element, including repeated ones. */
#include "tlfs/program.h"

TLFS_GUEST(TL0362)
{
    ENABLE_HYPERCALLS();
    for (unsigned i = 0; i < 8; ++i)
        store(PAGE(i), MARK(i));
    for (unsigned i = 0; i < 1; ++i) {
        map(i, PAGE(i) | PTE_RW);
        CHECK_EQ(load(WINDOW(i)), MARK(i));
        map(i, PAGE(i + 4) | PTE_RW);
    }
    for (unsigned i = 0; i < 20; ++i)
        flush_entry(vp, i, WINDOW(0));
    uint64_t result = flush_list(vp, read_cr3(), 0, 1, 20);
    CHECK_EQ(STATUS(result), 0);
    CHECK_EQ(REPS(result), 20);
    for (unsigned i = 0; i < 1; ++i)
        CHECK_EQ(load(WINDOW(i)), MARK(i + 4));
}

TLFS_PROGRAM_TEST(TL0362, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0362, test,
                   "List entries that repeat an address complete every rep",
                   TLFS_SPEC_V6_0B, "9.4");
