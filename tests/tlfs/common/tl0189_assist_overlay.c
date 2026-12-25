/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 7.8.7 covers the GPA with an overlay and makes the underlying page accessible
 * again afterwards.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0189)
{
    fill_page(PAGE(0), MARK(0));
    wrmsr(MSR_ASSIST, PAGE(0) | ENABLE);
    fill_page(PAGE(0), MARK(0x1000));
    wrmsr(MSR_ASSIST, PAGE(0));
    CHECK_PAGE(PAGE(0), MARK(0));
}

TLFS_PROGRAM_TEST(TL0189, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL0189, test,
                   "VP assist page covers RAM and disabling it uncovers the original contents",
                   TLFS_SPEC_V6_0B, "7.8.7");
