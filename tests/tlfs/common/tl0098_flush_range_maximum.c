/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 allows a list entry to cover up to 4096 pages. */
#include "tlfs/program.h"

TLFS_GUEST(TL0098)
{
    /* A second table maps the last page of the range that starts at WINDOW(0). */
    uint64_t last = WINDOW(4095), table = PAGE(8), entry = table + 8 * (last >> 12 & 511);
    ENABLE_HYPERCALLS();
    store(TLFS_STATE_BASE + 2 * TLFS_STATE_PAGE + 8 * (last >> 21), table | PTE_RW);
    for (unsigned i = 0; i < 4; ++i)
        store(PAGE(i), MARK(i));
    map(0, PAGE(0) | PTE_RW);
    store(entry, PAGE(1) | PTE_RW);
    CHECK_EQ(load(WINDOW(0)), MARK(0));
    CHECK_EQ(load(last), MARK(1));
    map(0, PAGE(2) | PTE_RW);
    store(entry, PAGE(3) | PTE_RW);
    flush_entry(vp, 0, WINDOW(0) | 4095);
    CHECK_EQ(STATUS(flush_list(vp, read_cr3(), 0, 1, 1)), 0);
    CHECK_EQ(load(WINDOW(0)), MARK(2));
    CHECK_EQ(load(last), MARK(3));
}

TLFS_PROGRAM_TEST(TL0098, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0098, test,
                   "List entry with 4095 additional pages flushes its first and last page",
                   TLFS_SPEC_V6_0B, "9.4");
