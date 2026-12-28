/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 9.4 applies the flush to every address space with
 * HV_FLUSH_ALL_VIRTUAL_ADDRESS_SPACES.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0356)
{
    uint64_t first = read_cr3(), second = PAGE(8);
    if (vp == 0) {
        ENABLE_HYPERCALLS();
        build_space(8);
        for (unsigned i = 0; i < 4; ++i)
            store(PAGE(i), MARK(i));
        map(0, PAGE(0) | PTE_RW);
        store(PAGE(11), PAGE(1) | PTE_RW);
    }
    SYNC();
    if (vp == 1) {
        CHECK_EQ(load(WINDOW(0)), MARK(0));
        write_cr3(second);
        CHECK_EQ(load(WINDOW(0)), MARK(1));
    }
    SYNC();
    if (vp == 0) {
        map(0, PAGE(2) | PTE_RW);
        store(PAGE(11), PAGE(3) | PTE_RW);
        CHECK_EQ(STATUS(flush_space(vp, 0, FLUSH_ALL_SPACES, 2)), 0);
    }
    SYNC();
    if (vp == 1) {
        CHECK_EQ(load(WINDOW(0)), MARK(3));
        write_cr3(first);
        CHECK_EQ(load(WINDOW(0)), MARK(2));
    }
}

TLFS_PROGRAM_TEST(TL0356, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0356, test,
                   "Flush of all spaces covers two address spaces used in turn by VP1",
                   TLFS_SPEC_V6_0B, "9.4");
