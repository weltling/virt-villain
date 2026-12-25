/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 5.2.1 covers the GPA with an overlay and makes the underlying page accessible
 * again afterwards.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0176)
{
    enum { CALL_UNASSIGNED = 0x0005 };
    fill_page(PAGE(0), MARK(0));
    wrmsr(MSR_GUEST_OS_ID, OS_ID);
    wrmsr(MSR_HYPERCALL, PAGE(0) | ENABLE);
    CHECK_EQ(STATUS(hypercall_at(PAGE(0), CALL_UNASSIGNED, 0, 0)), INVALID_CODE);
    wrmsr(MSR_HYPERCALL, PAGE(0));
    CHECK_PAGE(PAGE(0), MARK(0));
}

TLFS_PROGRAM_TEST(TL0176, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0176, test,
                   "Hypercall page covers RAM and disabling it uncovers the original contents",
                   TLFS_SPEC_V6_0B, "5.2.1");
