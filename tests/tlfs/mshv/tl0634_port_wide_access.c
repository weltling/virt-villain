/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 8.9 describes how the parent intercepts port accesses. */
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
    PARENT_EQ(parent_intercept(parent, INTERCEPT_IO_PORT, ACCESS_READ | ACCESS_WRITE, PORT + 1), 0);
    return TEST_PASS;
}

static test_result_t message(struct tlfs_parent *parent, unsigned vp,
                             const struct parent_message *message)
{
    PARENT_EQ(message->type, MESSAGE_IO_PORT);
    PARENT_EQ(message->io.port_number, parent->data->shared[0] ? PORT : PORT - 2);
    ++parent->data->shared[0];
    return parent_skip(parent, vp, message);
}

TLFS_GUEST(TL0634)
{
    port_out(4, PORT - 2, 0x11223344);
    CHECK_EQ(SHARED[0], 1);
    /* Two intercepted ports still cause one message. */
    PARENT_CALL(0);
    port_out(2, PORT, 0x1122);
    CHECK_EQ(SHARED[0], 2);
}

TLFS_PROGRAM_TEST(TL0634, .message = message, .call = call, .prepare = prepare)

REGISTER_TLFS_TEST(TL0634, test,
                   "Wide access that only touches an intercepted neighbor port is intercepted",
                   TLFS_SPEC_V6_0B, "8.9");
