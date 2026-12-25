/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 9.4 encodes the number of additional pages in the low 12 bits of a list
 * entry.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0097)
{
    ENABLE_HYPERCALLS();
    for (unsigned i = 0; i < 8; ++i)
        store(PAGE(i), MARK(i));
    for (unsigned i = 0; i < 4; ++i) {
        map(i, PAGE(i) | PTE_RW);
        CHECK_EQ(load(WINDOW(i)), MARK(i));
        map(i, PAGE(i + 4) | PTE_RW);
    }
    flush_entry(vp, 0, WINDOW(0) | 3);
    CHECK_EQ(STATUS(flush_list(vp, read_cr3(), 0, 1, 1)), 0);
    for (unsigned i = 0; i < 4; ++i)
        CHECK_EQ(load(WINDOW(i)), MARK(i + 4));
}

TLFS_PROGRAM_TEST(TL0097, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0097, test, "Low 12 bits of a list entry flush that many additional pages",
                   TLFS_SPEC_V6_0B, "9.4");
