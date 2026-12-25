/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 12.7 covers the GPA with an overlay and makes the underlying page accessible
 * again afterwards.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0191)
{
    fill_page(PAGE(0), MARK(0));
    wrmsr(MSR_TSC_PAGE, PAGE(0) | ENABLE);
    wrmsr(MSR_TSC_PAGE, PAGE(0));
    CHECK_PAGE(PAGE(0), MARK(0));
}

TLFS_PROGRAM_TEST(TL0191, .privileges = TLFS_ACCESS_CLOCK | TLFS_ACCESS_TSC_PAGE)

REGISTER_TLFS_TEST(TL0191, test, "Reference TSC page covers RAM and uncovers it when disabled",
                   TLFS_SPEC_V6_0B, "12.7");
