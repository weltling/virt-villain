/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.11 sends only the first PayloadSize bytes of a message. */
#include "tlfs/program.h"

TLFS_GUEST(TL0306)
{
    ENABLE_HYPERCALLS();
    store(INPUT(vp), TLFS_CONNECTION_ID);
    store(INPUT(vp) + 8, 0x1234 | UINT64_C(8) << 32);
    for (unsigned i = 0; i < 30; ++i)
        store(INPUT(vp) + 16 + 8 * i, MARK(i));
    CHECK_EQ(STATUS(hypercall(CALL_POST_MESSAGE, INPUT(vp), 0)), 0);
    CHECK_EQ(load(OUTPUT(vp) + 16), MARK(0));
    for (unsigned i = 1; i < 30; ++i)
        CHECK_NE(load(OUTPUT(vp) + 16 + 8 * i), MARK(i));
}

TLFS_PROGRAM_TEST(TL0306, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_POST_MESSAGES,
                  .connection = TLFS_CONNECTION_CHECKED_MESSAGE)

REGISTER_TLFS_TEST(TL0306, test, "Parent receives only PayloadSize bytes of a short message",
                   TLFS_SPEC_V6_0B, "11.11");
