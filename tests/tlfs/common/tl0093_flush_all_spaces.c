/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 9.4 applies a flush to every address space with
 * HV_FLUSH_ALL_VIRTUAL_ADDRESS_SPACES.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0093)
{
    uint64_t space = PAGE(8), table = PAGE(11);
    if (vp == 0) {
        ENABLE_HYPERCALLS();
        build_space(8);
        store(PAGE(0), MARK(0));
        store(PAGE(1), MARK(1));
        store(table, PAGE(0) | PTE_RW);
    }
    SYNC();
    if (vp == 1) {
        write_cr3(space);
        CHECK_EQ(load(WINDOW(0)), MARK(0));
    }
    SYNC();
    if (vp == 0) {
        store(table, PAGE(1) | PTE_RW);
        CHECK_EQ(STATUS(flush_space(vp, read_cr3(), FLUSH_ALL_SPACES, 2)), 0);
    }
    SYNC();
    if (vp == 1)
        CHECK_EQ(load(WINDOW(0)), MARK(1));
}

TLFS_PROGRAM_TEST(TL0093, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0093, test, "Flush of all address spaces takes effect on VP1 in another space",
                   TLFS_SPEC_V6_0B, "9.4");
