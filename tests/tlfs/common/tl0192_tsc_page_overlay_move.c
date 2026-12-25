/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 5.2.1 covers the GPA with an overlay and makes the underlying page accessible
 * again afterwards.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0192)
{
    fill_page(PAGE(0), MARK(0));
    wrmsr(MSR_TSC_PAGE, PAGE(0) | ENABLE);
    wrmsr(MSR_TSC_PAGE, PAGE(1) | ENABLE);
    /* A sequence of zero means that the hypervisor offers no reference TSC. */
    if (!load32(PAGE(1)))
        UNSUPPORTED();
    CHECK_NE(load(PAGE(1) + 8), 0);
    CHECK_PAGE(PAGE(0), MARK(0));
}

TLFS_PROGRAM_TEST(TL0192, .privileges = TLFS_ACCESS_CLOCK | TLFS_ACCESS_TSC_PAGE)

REGISTER_TLFS_TEST(TL0192, test, "Moving the reference TSC page uncovers the old page",
                   TLFS_SPEC_V6_0B, "5.2.1");
