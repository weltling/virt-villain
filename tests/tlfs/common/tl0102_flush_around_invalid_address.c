/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 ignores invalid addresses and still processes the other list entries. */
#include "tlfs/program.h"

TLFS_GUEST(TL0102)
{
    ENABLE_HYPERCALLS();
    for (unsigned i = 0; i < 4; ++i)
        store(PAGE(i), MARK(i));
    for (unsigned i = 0; i < 2; ++i) {
        map(i, PAGE(i) | PTE_RW);
        CHECK_EQ(load(WINDOW(i)), MARK(i));
        map(i, PAGE(i + 2) | PTE_RW);
        flush_entry(vp, 2 * i, WINDOW(i));
    }
    flush_entry(vp, 1, UINT64_C(0x0000800000000000));
    uint64_t result = flush_list(vp, read_cr3(), 0, 1, 3);
    CHECK_EQ(STATUS(result), 0);
    CHECK_EQ(REPS(result), 3);
    for (unsigned i = 0; i < 2; ++i)
        CHECK_EQ(load(WINDOW(i)), MARK(i + 2));
}

TLFS_PROGRAM_TEST(TL0102, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0102, test, "Valid entries around a noncanonical entry are still flushed",
                   TLFS_SPEC_V6_0B, "9.4");
