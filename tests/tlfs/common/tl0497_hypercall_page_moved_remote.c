/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 5.2.1 describes overlay pages, which cover whatever is mapped at their GPA. */
#include "tlfs/program.h"

TLFS_GUEST(TL0497)
{
    enum { CALL_UNASSIGNED = 0x0005 };
    if (vp == 1)
        wrmsr(MSR_GUEST_OS_ID, OS_ID);
    for (unsigned i = 0; i < 500; ++i) {
        SYNC();
        if (vp == 1)
            wrmsr(MSR_HYPERCALL, PAGE(i & 1) | ENABLE);
        SYNC();
        CHECK_EQ(STATUS(hypercall_at(PAGE(i & 1), CALL_UNASSIGNED, 0, 0)), INVALID_CODE);
    }
}

TLFS_PROGRAM_TEST(TL0497, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0497, test,
                   "Hypercall page moved by VP1 works on both VPs at once",
                   TLFS_SPEC_V6_0B, "5.2.1");
