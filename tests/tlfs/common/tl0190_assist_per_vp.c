/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 7.8.7 provides one VP assist page for each VP, which the guest can read and
 * write.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0190)
{
    wrmsr(MSR_ASSIST, PAGE(vp) | ENABLE);
    /* Skip the first quadword, which holds the EOI assist field. */
    for (unsigned i = 8; i < TLFS_STATE_PAGE; i += 8)
        store(PAGE(vp) + i, MARK(vp * 0x1000 + i));
    SYNC();
    for (unsigned i = 8; i < TLFS_STATE_PAGE; i += 8)
        CHECK_EQ(load(PAGE(vp) + i), MARK(vp * 0x1000 + i));
}

TLFS_PROGRAM_TEST(TL0190, .vps = 2, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL0190, test, "VP assist page is writable and separate for each VP",
                   TLFS_SPEC_V6_0B, "7.8.7");
