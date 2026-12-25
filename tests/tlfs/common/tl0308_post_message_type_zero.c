/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.11 rejects the message type zero. */
#include "tlfs/program.h"

TLFS_GUEST(TL0308)
{
    ENABLE_HYPERCALLS();
    store(INPUT(vp), TLFS_CONNECTION_ID);
    store(INPUT(vp) + 8, 0 | UINT64_C(8) << 32);
    CHECK_EQ(STATUS(hypercall(CALL_POST_MESSAGE, INPUT(vp), 0)), INVALID_PARAMETER);
}

TLFS_PROGRAM_TEST(TL0308, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_POST_MESSAGES,
                  .connection = TLFS_CONNECTION_CHECKED_MESSAGE)

REGISTER_TLFS_TEST(TL0308, test, "Message type zero gives INVALID_PARAMETER",
                   TLFS_SPEC_V6_0B, "11.11");
