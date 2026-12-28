/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 5.2.1 moves an overlay when its MSR changes, which uncovers the old page. */
#include "tlfs/program.h"

TLFS_GUEST(TL0570)
{
    enum { CALL_UNASSIGNED = 0x0005 };
    if (vp == 0) {
        store(PAGE(0), MARK(0));
        store(PAGE(1), MARK(1));
        wrmsr(MSR_GUEST_OS_ID, OS_ID);
    }
    for (unsigned i = 0; i < 500; ++i) {
        SYNC();
        if (vp == (i >> 1 & 1))
            wrmsr(MSR_HYPERCALL, PAGE(i & 1) | ENABLE);
        SYNC();
        CHECK_EQ(load(PAGE(!(i & 1))), MARK(!(i & 1)));
        CHECK_NE(load(PAGE(i & 1)), MARK(i & 1));
        CHECK_EQ(STATUS(hypercall_at(PAGE(i & 1), CALL_UNASSIGNED, 0, 0)), INVALID_CODE);
    }
}

TLFS_PROGRAM_TEST(TL0570, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0570, test,
                   "Overlay moves in a loop never expose the wrong page",
                   TLFS_SPEC_V6_0B, "5.2.1");
