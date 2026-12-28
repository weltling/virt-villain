/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 makes a changed page size visible after a flush. */
#include "tlfs/program.h"

TLFS_GUEST(TL0349)
{
    /* The 2 MiB page at 8 MiB maps the first guest RAM. */
    uint64_t large = 0x800000, table = PAGE(8);
    uint64_t directory = TLFS_STATE_BASE + 2 * TLFS_STATE_PAGE + 8 * (large >> 21);
    ENABLE_HYPERCALLS();
    store(PAGE(0), MARK(0));
    store(PAGE(1), MARK(1));
    store(table + 8 * (PAGE(0) >> 12), PAGE(1) | PTE_RW);
    store(directory, table | PTE_RW);
    CHECK_EQ(load(large + PAGE(0)), MARK(1));
    store(directory, PTE_LARGE | PTE_RW);
    CHECK_EQ(STATUS(flush_space(vp, read_cr3(), 0, 1)), 0);
    CHECK_EQ(load(large + PAGE(0)), MARK(0));
}

TLFS_PROGRAM_TEST(TL0349, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0349, test,
                   "Merging 4 KiB pages into a 2 MiB page is visible after a flush",
                   TLFS_SPEC_V6_0B, "9.4");
