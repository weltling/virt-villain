/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 5.2.1 describes overlay pages, which cover whatever is mapped at their GPA. */
#include "tlfs/program.h"

TLFS_GUEST(TL0498)
{
    enum { CALL_UNASSIGNED = 0x0005 };
    if (vp == 0) {
        fill_page(PAGE(0), MARK(0));
        wrmsr(MSR_GUEST_OS_ID, OS_ID);
        wrmsr(MSR_HYPERCALL, PAGE(0) | ENABLE);
        CHECK_EQ(STATUS(hypercall_at(PAGE(0), CALL_UNASSIGNED, 0, 0)), INVALID_CODE);
    }
    SYNC();
    if (vp == 1)
        wrmsr(MSR_HYPERCALL, 0);
    SYNC();
    CHECK_PAGE(PAGE(0), MARK(0));
    CHECK_EQ(rdmsr(MSR_HYPERCALL) & ENABLE, 0);
}

TLFS_PROGRAM_TEST(TL0498, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0498, test,
                   "Hypercall page disabled by VP1 is uncovered for VP0",
                   TLFS_SPEC_V6_0B, "5.2.1");
