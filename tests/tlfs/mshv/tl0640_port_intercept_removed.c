/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 6.1 describes how the parent intercepts port accesses. */
#include "tlfs/parent.h"

enum { PORT = 0x90 };

static test_result_t prepare(struct tlfs_parent *parent)
{
    PARENT_EQ(parent_intercept(parent, INTERCEPT_IO_PORT, ACCESS_READ | ACCESS_WRITE, PORT), 0);
    return TEST_PASS;
}

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)vp;
    (void)code;
    PARENT_EQ(parent_intercept(parent, INTERCEPT_IO_PORT, 0, PORT), 0);
    return TEST_PASS;
}

static test_result_t message(struct tlfs_parent *parent, unsigned vp,
                             const struct parent_message *message)
{
    ++parent->data->shared[0];
    return parent_skip(parent, vp, message);
}

TLFS_GUEST(TL0640)
{
    port_out(1, PORT, 0);
    CHECK_EQ(SHARED[0], 1);
    PARENT_CALL(0);
    port_out(1, PORT, 0);
    CHECK_EQ(port_in(1, PORT, 0), 0xff);
    CHECK_EQ(SHARED[0], 1);
}

TLFS_PROGRAM_TEST(TL0640, .message = message, .call = call, .prepare = prepare)

REGISTER_TLFS_TEST(TL0640, test,
                   "Intercept removed again lets accesses complete without a message",
                   TLFS_SPEC_V6_0B, "6.1");
