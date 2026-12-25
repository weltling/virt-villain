/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 flushes the entire large page that contains a listed address. */
#include "tlfs/program.h"

TLFS_GUEST(TL0099)
{
    /* The 2 MiB page at 8 MiB maps the first 2 MiB of guest RAM. */
    uint64_t large = 0x800000, table = PAGE(8);
    uint64_t directory = TLFS_STATE_BASE + 2 * TLFS_STATE_PAGE + 8 * (large >> 21);
    ENABLE_HYPERCALLS();
    for (unsigned i = 0; i < 4; ++i)
        store(PAGE(i), MARK(i));
    store(directory, PTE_LARGE | PTE_RW);
    CHECK_EQ(load(large + PAGE(0)), MARK(0));
    CHECK_EQ(load(large + PAGE(1)), MARK(1));
    store(table + 8 * (PAGE(0) >> 12), PAGE(2) | PTE_RW);
    store(table + 8 * (PAGE(1) >> 12), PAGE(3) | PTE_RW);
    store(directory, table | PTE_RW);
    flush_entry(vp, 0, large + 0x180000);
    CHECK_EQ(STATUS(flush_list(vp, read_cr3(), 0, 1, 1)), 0);
    CHECK_EQ(load(large + PAGE(0)), MARK(2));
    CHECK_EQ(load(large + PAGE(1)), MARK(3));
}

TLFS_PROGRAM_TEST(TL0099, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0099, test, "List entry inside a 2 MiB mapping flushes the whole large page",
                   TLFS_SPEC_V6_0B, "9.4");
