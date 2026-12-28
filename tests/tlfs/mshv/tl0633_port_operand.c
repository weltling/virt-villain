/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 8.9 describes how the parent intercepts port accesses. */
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
    PARENT_EQ(message->io.port_number, PORT);
    /* The immediate form takes two bytes and the DX form takes one. */
    PARENT_EQ(INSTRUCTION_LENGTH(message), 2 - parent->data->shared[0]);
    ++parent->data->shared[0];
    return parent_skip(parent, vp, message);
}

TLFS_GUEST(TL0633)
{
    __asm__ volatile ("outb %%al, %0" :: "i"(PORT) : "memory");
    __asm__ volatile ("outb %%al, %%dx" :: "d"(PORT) : "memory");
    CHECK_EQ(SHARED[0], 2);
}

TLFS_PROGRAM_TEST(TL0633, .message = message, .prepare = prepare)

REGISTER_TLFS_TEST(TL0633, test,
                   "Port in an immediate operand and in DX report the same number",
                   TLFS_SPEC_V6_0B, "8.9");
