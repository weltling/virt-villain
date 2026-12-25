/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.11 rejects a flag number that is not below the flag count of the port. */
#include "tlfs/program.h"

TLFS_GUEST(TL0311)
{
    /* The port of the provider has one flag. */
    ENABLE_HYPERCALLS();
    CHECK_EQ(STATUS(hypercall(CALL_SIGNAL_EVENT | CALL_FAST,
                              TLFS_CONNECTION_ID | UINT64_C(1) << 32, 0)), INVALID_PARAMETER);
    host_call(TLFS_HOST_READ_EVENTS);
    CHECK_EQ(SHARED[SHARED_HOST_RESULT], 0);
}

TLFS_PROGRAM_TEST(TL0311, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_SIGNAL_EVENTS, .connection = TLFS_CONNECTION_EVENT)

REGISTER_TLFS_TEST(TL0311, test, "Flag number at the port flag count gives INVALID_PARAMETER",
                   TLFS_SPEC_V6_0B, "11.11");
