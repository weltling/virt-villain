/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.9 clears the page to zero when the VP is created. */
#include "tlfs/program.h"

TLFS_GUEST(TL0185)
{
    fill_page(PAGE(0), MARK(0));
    wrmsr(MSR_SIEFP, PAGE(0) | ENABLE);
    for (unsigned i = 0; i < TLFS_STATE_PAGE; i += 8)
        CHECK_EQ(load(PAGE(0) + i), 0);
}

TLFS_PROGRAM_TEST(TL0185, .privileges = TLFS_ACCESS_SYNIC, .synic_overlay = true)

REGISTER_TLFS_TEST(TL0185, test, "SIEF page reads as zero after the first enable over nonzero RAM",
                   TLFS_SPEC_V6_0B, "11.9");
