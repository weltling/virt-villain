/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 5.2.1 covers the GPA with an overlay and makes the underlying page accessible
 * again afterwards.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0178)
{
    fill_page(PAGE(0), MARK(0));
    wrmsr(MSR_GUEST_OS_ID, OS_ID);
    wrmsr(MSR_HYPERCALL, PAGE(0) | ENABLE);
    wrmsr(MSR_GUEST_OS_ID, 0);
    CHECK_PAGE(PAGE(0), MARK(0));
}

TLFS_PROGRAM_TEST(TL0178, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0178, test,
                   "Clearing the guest OS ID uncovers the RAM below the hypercall page",
                   TLFS_SPEC_V6_0B, "5.2.1");
