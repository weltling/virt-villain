/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 8.9 describes how the parent intercepts port accesses. */
#include "tlfs/parent.h"

enum { PORT = 0x90 };

static test_result_t prepare(struct tlfs_parent *parent)
{
    PARENT_EQ(parent_intercept(parent, INTERCEPT_IO_PORT, ACCESS_READ | ACCESS_WRITE, PORT), 0);
    return TEST_PASS;
}

TLFS_GUEST(TL0635)
{
    /* A message would end the test. */
    for (unsigned size = 1; size <= 4; size *= 2) {
        port_out(size, PORT + 1, 0x11223344);
        CHECK_EQ(port_in(size, PORT + 1, 0), UINT32_MAX >> (32 - 8 * size));
    }
    port_out(1, PORT - 1, 0x11);
    CHECK_EQ(port_in(1, PORT - 1, 0), 0xff);
}

TLFS_PROGRAM_TEST(TL0635, .prepare = prepare)

REGISTER_TLFS_TEST(TL0635, test,
                   "Ports next to an intercepted port discard writes and return all bits set",
                   TLFS_SPEC_V6_0B, "8.9");
