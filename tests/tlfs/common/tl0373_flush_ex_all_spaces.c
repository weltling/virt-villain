/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 9.4 applies the flush to every address space with
 * HV_FLUSH_ALL_VIRTUAL_ADDRESS_SPACES.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0373)
{
    if (vp == 0) {
        ENABLE_HYPERCALLS();
        build_space(8);
        flush_input_ex(vp, FLUSH_ALL_SPACES, SET_SPARSE, 1, 2);
        store(PAGE(0), MARK(0));
        store(PAGE(1), MARK(1));
        store(PAGE(11), PAGE(0) | PTE_RW);
    }
    SYNC();
    if (vp == 1) {
        write_cr3(PAGE(8));
        CHECK_EQ(load(WINDOW(0)), MARK(0));
    }
    SYNC();
    if (vp == 0) {
        store(PAGE(11), PAGE(1) | PTE_RW);
        CHECK_EQ(STATUS(flush_space_ex(vp, 1)), 0);
    }
    SYNC();
    if (vp == 1)
        CHECK_EQ(load(WINDOW(0)), MARK(1));
}

TLFS_PROGRAM_TEST(TL0373, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH | TLFS_CALL_EX_MASKS)

REGISTER_TLFS_TEST(TL0373, test,
                   "Ex flush of all spaces with a sparse set reaches VP1",
                   TLFS_SPEC_V6_0B, "9.4");
