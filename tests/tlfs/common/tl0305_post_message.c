/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.11 delivers the message type and payload to the partition of the port. */
#include "tlfs/program.h"

TLFS_GUEST(TL0305)
{
    ENABLE_HYPERCALLS();
    store(INPUT(vp), TLFS_CONNECTION_ID);
    store(INPUT(vp) + 8, 0x1234 | UINT64_C(240) << 32);
    for (unsigned i = 0; i < 30; ++i)
        store(INPUT(vp) + 16 + 8 * i, MARK(i));
    CHECK_EQ(STATUS(hypercall(CALL_POST_MESSAGE, INPUT(vp), 0)), 0);
    /* The provider returns the received message in the output page. */
    CHECK_EQ(load(OUTPUT(vp) + 8), 0x1234 | UINT64_C(240) << 32);
    for (unsigned i = 0; i < 30; ++i)
        CHECK_EQ(load(OUTPUT(vp) + 16 + 8 * i), MARK(i));
}

TLFS_PROGRAM_TEST(TL0305, .privileges = TLFS_HV_ACCESS_HYPERCALL | TLFS_ACCESS_SYNIC,
                  .call_privileges = TLFS_ACCESS_POST_MESSAGES,
                  .connection = TLFS_CONNECTION_MESSAGE)

REGISTER_TLFS_TEST(TL0305, test,
                   "Parent receives a posted message with its type and full 240 byte payload",
                   TLFS_SPEC_V6_0B, "11.11");
