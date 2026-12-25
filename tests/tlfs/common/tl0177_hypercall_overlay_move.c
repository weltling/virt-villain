/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 5.2.1 covers the GPA with an overlay and makes the underlying page accessible
 * again afterwards.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0177)
{
    enum { CALL_UNASSIGNED = 0x0005 };
    fill_page(PAGE(0), MARK(0));
    wrmsr(MSR_GUEST_OS_ID, OS_ID);
    wrmsr(MSR_HYPERCALL, PAGE(0) | ENABLE);
    wrmsr(MSR_HYPERCALL, PAGE(1) | ENABLE);
    CHECK_EQ(STATUS(hypercall_at(PAGE(1), CALL_UNASSIGNED, 0, 0)), INVALID_CODE);
    CHECK_PAGE(PAGE(0), MARK(0));
}

TLFS_PROGRAM_TEST(TL0177, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0177, test,
                   "Moving the hypercall page uncovers the old page and the new page is callable",
                   TLFS_SPEC_V6_0B, "5.2.1");
