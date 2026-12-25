/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.11 returns HV_STATUS_ACCESS_DENIED without the SignalEvents privilege. */
#include "tlfs/program.h"

TLFS_GUEST(TL0135)
{
    ENABLE_HYPERCALLS();
    CHECK_EQ(STATUS(hypercall(CALL_SIGNAL_EVENT | CALL_FAST, TLFS_CONNECTION_ID, 0)),
             ACCESS_DENIED);
}

TLFS_PROGRAM_TEST(TL0135, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .withheld_calls = TLFS_ACCESS_SIGNAL_EVENTS)

REGISTER_TLFS_TEST(TL0135, test, "HvSignalEvent returns ACCESS_DENIED without SignalEvents",
                   TLFS_SPEC_V6_0B, "11.11");
