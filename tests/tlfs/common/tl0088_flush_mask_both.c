/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 applies a flush to every VP in the processor mask, including the caller. */
#include "tlfs/program.h"

TLFS_GUEST(TL0088)
{
    if (vp == 0) {
        ENABLE_HYPERCALLS();
        store(PAGE(0), MARK(0));
        store(PAGE(1), MARK(1));
        map(0, PAGE(0) | PTE_RW);
    }
    SYNC();
    CHECK_EQ(load(WINDOW(0)), MARK(0));
    SYNC();
    if (vp == 0) {
        map(0, PAGE(1) | PTE_RW);
        CHECK_EQ(STATUS(flush_space(vp, read_cr3(), 0, 3)), 0);
    }
    SYNC();
    CHECK_EQ(load(WINDOW(0)), MARK(1));
}

TLFS_PROGRAM_TEST(TL0088, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0088, test, "One mask with both VPs flushes the caller and VP1",
                   TLFS_SPEC_V6_0B, "9.4");
