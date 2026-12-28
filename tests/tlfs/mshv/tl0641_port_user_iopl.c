/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 13.2 describes how the parent intercepts port accesses. */
#include "tlfs/parent.h"

enum { PORT = 0x90 };

static test_result_t prepare(struct tlfs_parent *parent)
{
    PARENT_EQ(parent_intercept(parent, INTERCEPT_IO_PORT, ACCESS_READ | ACCESS_WRITE, PORT), 0);
    return TEST_PASS;
}

static test_result_t message(struct tlfs_parent *parent, unsigned vp,
                             const struct parent_message *message)
{
    PARENT_EQ(message->type, MESSAGE_IO_PORT);
    PARENT_EQ(message->header.execution_state & STATE_CPL, 3);
    PARENT_EQ(message->io.rax & 0xff, 0x5a);
    ++parent->data->shared[0];
    return parent_skip(parent, vp, message);
}

TLFS_GUEST(TL0641)
{
    CHECK_EQ(TRY_USER_FLAGS(state, 0x3002, "outb %%al, $0x90", 0x5a), 0);
    CHECK_EQ(SHARED[0], 1);
    /* IOPL 0 without a permission bitmap raises #GP before the intercept. */
    CHECK_FAULT(TRY_USER(state, "outb %%al, $0x90", 0x5a), VECTOR_GP);
    CHECK_FAULT(TRY_USER(state, "inb $0x90, %%al", 0), VECTOR_GP);
    CHECK_EQ(SHARED[0], 1);
}

TLFS_PROGRAM_TEST(TL0641, .user = true, .message = message, .prepare = prepare)

REGISTER_TLFS_TEST(TL0641, test,
                   "User mode reaches the port intercept only with the I/O privilege",
                   TLFS_SPEC_V6_0B, "13.2");
