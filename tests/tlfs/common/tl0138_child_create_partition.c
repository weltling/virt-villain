/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 4.2.2 requires the CreatePartitions privilege for HvCreatePartition. */
#include "tlfs/program.h"

TLFS_GUEST(TL0138)
{
    enum { CALL_CREATE_PARTITION = 0x0040 };
    ENABLE_HYPERCALLS();
    CHECK_NE(STATUS(hypercall(CALL_CREATE_PARTITION, INPUT(vp), OUTPUT(vp))), 0);
}

TLFS_PROGRAM_TEST(TL0138, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .withheld_calls = TLFS_ACCESS_CREATE_PARTITIONS)

REGISTER_TLFS_TEST(TL0138, test, "HvCreatePartition fails without CreatePartitions",
                   TLFS_SPEC_V6_0B, "4.2.2");
