/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.11 returns HV_STATUS_ACCESS_DENIED without the PostMessages privilege. */
#include "tlfs/program.h"

TLFS_GUEST(TL0134)
{
    ENABLE_HYPERCALLS();
    store(INPUT(vp), TLFS_CONNECTION_ID);
    store(INPUT(vp) + 8, 1 | UINT64_C(8) << 32);
    CHECK_EQ(STATUS(hypercall(CALL_POST_MESSAGE, INPUT(vp), 0)), ACCESS_DENIED);
}

TLFS_PROGRAM_TEST(TL0134, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .withheld_calls = TLFS_ACCESS_POST_MESSAGES)

REGISTER_TLFS_TEST(TL0134, test, "HvPostMessage returns ACCESS_DENIED without PostMessages",
                   TLFS_SPEC_V6_0B, "11.11");
