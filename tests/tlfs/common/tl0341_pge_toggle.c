/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.1 removes global translations when CR4.PGE changes. */
#include "tlfs/program.h"

TLFS_GUEST(TL0341)
{
    store(PAGE(0), MARK(0));
    store(PAGE(1), MARK(1));
    map(0, PAGE(0) | PTE_RW | PTE_GLOBAL);
    CHECK_EQ(load(WINDOW(0)), MARK(0));
    map(0, PAGE(1) | PTE_RW | PTE_GLOBAL);
    write_cr4(read_cr4() ^ CR4_PGE);
    write_cr4(read_cr4() ^ CR4_PGE);
    CHECK_EQ(load(WINDOW(0)), MARK(1));
}

TLFS_PROGRAM_TEST(TL0341)

REGISTER_TLFS_TEST(TL0341, test,
                   "Toggling CR4.PGE removes global translations",
                   TLFS_SPEC_V6_0B, "9.1");
