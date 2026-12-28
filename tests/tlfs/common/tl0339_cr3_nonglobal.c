/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.1 removes all translations that are not global with MOV to CR3. */
#include "tlfs/program.h"

TLFS_GUEST(TL0339)
{
    store(PAGE(0), MARK(0));
    store(PAGE(1), MARK(1));
    map(0, PAGE(0) | PTE_RW);
    CHECK_EQ(load(WINDOW(0)), MARK(0));
    map(0, PAGE(1) | PTE_RW);
    write_cr3(read_cr3());
    CHECK_EQ(load(WINDOW(0)), MARK(1));
}

TLFS_PROGRAM_TEST(TL0339)

REGISTER_TLFS_TEST(TL0339, test,
                   "MOV to CR3 removes nonglobal translations",
                   TLFS_SPEC_V6_0B, "9.1");
