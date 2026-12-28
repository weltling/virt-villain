/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 4.2.2 requires a privilege flag for each group of hypercalls. */
#include "tlfs/program.h"

TLFS_GUEST(TL0590)
{
    enum { CALL_CREATE_PORT = 0x0095, CALL_CONNECT_PORT = 0x0096 };
    ENABLE_HYPERCALLS();
    store(INPUT(vp), PARTITION_SELF);
    CHECK_NE(STATUS(hypercall(CALL_CREATE_PORT, INPUT(vp), OUTPUT(vp))), 0);
    CHECK_NE(STATUS(hypercall(CALL_CONNECT_PORT, INPUT(vp), OUTPUT(vp))), 0);
}

TLFS_PROGRAM_TEST(TL0590, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .withheld_calls = TLFS_ACCESS_CREATE_PORT | TLFS_ACCESS_CONNECT_PORT)

REGISTER_TLFS_TEST(TL0590, test,
                   "HvCreatePort and HvConnectPort fail without their privileges",
                   TLFS_SPEC_V6_0B, "4.2.2");
