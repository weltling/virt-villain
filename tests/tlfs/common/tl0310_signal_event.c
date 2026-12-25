/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.11 signals the event of the port that belongs to the connection. */
#include "tlfs/program.h"

TLFS_GUEST(TL0310)
{
    ENABLE_HYPERCALLS();
    CHECK_EQ(STATUS(hypercall(CALL_SIGNAL_EVENT | CALL_FAST, TLFS_CONNECTION_ID, 0)), 0);
    host_call(TLFS_HOST_READ_EVENTS);
    CHECK_EQ(SHARED[SHARED_HOST_RESULT], 1);
    store(INPUT(vp), TLFS_CONNECTION_ID);
    CHECK_EQ(STATUS(hypercall(CALL_SIGNAL_EVENT, INPUT(vp), 0)), 0);
    host_call(TLFS_HOST_READ_EVENTS);
    CHECK_EQ(SHARED[SHARED_HOST_RESULT], 1);
}

TLFS_PROGRAM_TEST(TL0310, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_SIGNAL_EVENTS, .connection = TLFS_CONNECTION_EVENT)

REGISTER_TLFS_TEST(TL0310, test, "HvSignalEvent on a valid connection reaches the parent",
                   TLFS_SPEC_V6_0B, "11.11");
