/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 6.1 requires that a port intercept covers reads and writes. */
#include "tlfs/parent.h"

enum { PORT = 0x90 };

static test_result_t prepare(struct tlfs_parent *parent)
{
    PARENT_EQ(parent_intercept(parent, INTERCEPT_IO_PORT, ACCESS_READ, PORT), INVALID_PARAMETER);
    PARENT_EQ(parent_intercept(parent, INTERCEPT_IO_PORT, ACCESS_WRITE, PORT), INVALID_PARAMETER);
    PARENT_EQ(parent_intercept(parent, INTERCEPT_IO_PORT, ACCESS_EXECUTE, PORT), INVALID_PARAMETER);
    return TEST_PASS;
}

TLFS_GUEST(TL0639)
{
    /* The parent checks the calls before the VP starts. */
}

TLFS_PROGRAM_TEST(TL0639, .prepare = prepare)

REGISTER_TLFS_TEST(TL0639, test,
                   "Port intercept with only one access type is rejected",
                   TLFS_SPEC_V6_0B, "6.1");
