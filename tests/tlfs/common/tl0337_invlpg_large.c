/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.1 removes the translation of an entire large page. */
#include "tlfs/program.h"

TLFS_GUEST(TL0337)
{
    /* The 2 MiB page at 8 MiB maps the first guest RAM. */
    uint64_t large = 0x800000, table = PAGE(8);
    uint64_t directory = TLFS_STATE_BASE + 2 * TLFS_STATE_PAGE + 8 * (large >> 21);
    store(PAGE(0), MARK(0));
    store(PAGE(1), MARK(1));
    store(directory, PTE_LARGE | PTE_RW);
    CHECK_EQ(load(large + PAGE(0)), MARK(0));
    store(table + 8 * (PAGE(0) >> 12), PAGE(1) | PTE_RW);
    store(directory, table | PTE_RW);
    invlpg(large + 0x180000);
    CHECK_EQ(load(large + PAGE(0)), MARK(1));
}

TLFS_PROGRAM_TEST(TL0337)

REGISTER_TLFS_TEST(TL0337, test,
                   "INVLPG removes a whole 2 MiB translation from any address inside it",
                   TLFS_SPEC_V6_0B, "9.1");
