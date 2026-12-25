/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 5.2.1 covers the GPA with an overlay and makes the underlying page accessible
 * again afterwards.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0187)
{
    fill_page(PAGE(0), MARK(0));
    wrmsr(MSR_SIMP, PAGE(0) | ENABLE);
    fill_page(PAGE(0), 0);
    wrmsr(MSR_SIMP, PAGE(1) | ENABLE);
    CHECK_PAGE(PAGE(0), MARK(0));
}

TLFS_PROGRAM_TEST(TL0187, .privileges = TLFS_ACCESS_SYNIC, .synic_overlay = true)

REGISTER_TLFS_TEST(TL0187, test, "Moving the SIM page uncovers the old page",
                   TLFS_SPEC_V6_0B, "5.2.1");
