/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 4.2.1 identifies the partition with a unique ID, which is never zero. */
#include "tlfs/program.h"

TLFS_GUEST(TL0332)
{
    enum { CALL_GET_PARTITION_ID = 0x0046 };
    if (vp == 0)
        ENABLE_HYPERCALLS();
    SYNC();
    CHECK_EQ(STATUS(hypercall(CALL_GET_PARTITION_ID, 0, OUTPUT(vp))), 0);
    CHECK_NE(load(OUTPUT(vp)), 0);
    CHECK_NE(load(OUTPUT(vp)), PARTITION_SELF);
    SYNC();
    CHECK_EQ(load(OUTPUT(0)), load(OUTPUT(1)));
}

TLFS_PROGRAM_TEST(TL0332, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_PARTITION_ID)

REGISTER_TLFS_TEST(TL0332, test, "HvGetPartitionId returns the same nonzero ID on both VPs",
                   TLFS_SPEC_V6_0B, "4.2.1");
