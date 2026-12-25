/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.13 shares the hypercall page between all VPs of the partition. */
#include "tlfs/program.h"

TLFS_GUEST(TL0172)
{
    enum { CALL_UNASSIGNED = 0x0005 };
    if (vp == 0)
        ENABLE_HYPERCALLS();
    SYNC();
    CHECK_EQ(STATUS(hypercall(CALL_UNASSIGNED, 0, 0)), INVALID_CODE);
}

TLFS_PROGRAM_TEST(TL0172, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0172, test, "VP1 calls through the hypercall page that VP0 enabled",
                   TLFS_SPEC_V6_0B, "3.13");
