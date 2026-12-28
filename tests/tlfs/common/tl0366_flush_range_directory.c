/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 flushes every page of a range that crosses a page directory entry. */
#include "tlfs/program.h"

TLFS_GUEST(TL0366)
{
    /* The range starts in the middle of the window and ends in the next 2 MiB. */
    uint64_t next = PAGE(8);
    ENABLE_HYPERCALLS();
    store(PAGE(0), MARK(0));
    store(PAGE(1), MARK(1));
    store(TLFS_STATE_BASE + 2 * TLFS_STATE_PAGE + 8 * (WINDOW(512) >> 21), next | PTE_RW);
    map(256, PAGE(0) | PTE_RW);
    store(next + 8 * 254, PAGE(0) | PTE_RW);
    CHECK_EQ(load(WINDOW(256)), MARK(0));
    CHECK_EQ(load(WINDOW(766)), MARK(0));
    map(256, PAGE(1) | PTE_RW);
    store(next + 8 * 254, PAGE(1) | PTE_RW);
    flush_entry(vp, 0, WINDOW(256) | 511);
    CHECK_EQ(STATUS(flush_list(vp, read_cr3(), 0, 1, 1)), 0);
    CHECK_EQ(load(WINDOW(256)), MARK(1));
    CHECK_EQ(load(WINDOW(766)), MARK(1));
}

TLFS_PROGRAM_TEST(TL0366, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0366, test,
                   "Range entry with 511 pages crosses a page directory entry",
                   TLFS_SPEC_V6_0B, "9.4");
