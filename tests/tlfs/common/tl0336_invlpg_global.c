/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.1 virtualizes the architectural way to invalidate translations. */
#include "tlfs/program.h"

TLFS_GUEST(TL0336)
{
    store(PAGE(0), MARK(0));
    store(PAGE(1), MARK(1));
    map(0, PAGE(0) | PTE_RW | PTE_GLOBAL);
    CHECK_EQ(load(WINDOW(0)), MARK(0));
    map(0, PAGE(1) | PTE_RW | PTE_GLOBAL);
    invlpg(WINDOW(0));
    CHECK_EQ(load(WINDOW(0)), MARK(1));
}

TLFS_PROGRAM_TEST(TL0336)

REGISTER_TLFS_TEST(TL0336, test,
                   "INVLPG removes a global 4 KiB translation",
                   TLFS_SPEC_V6_0B, "9.1");
