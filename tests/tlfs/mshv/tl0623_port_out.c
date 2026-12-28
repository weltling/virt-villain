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
    volatile uint64_t *shared = parent->data->shared;
    unsigned size = (unsigned)shared[0];
    PARENT_EQ(message->type, MESSAGE_IO_PORT);
    PARENT_EQ(message->io.port_number, PORT);
    PARENT_EQ(message->header.intercept_access_type, HV_INTERCEPT_ACCESS_WRITE);
    PARENT_EQ(message->io.access_info, size);
    PARENT_EQ(message->io.rax & (UINT64_MAX >> (64 - 8 * size)), shared[1]);
    ++shared[2];
    return parent_skip(parent, vp, message);
}

TLFS_GUEST(TL0623)
{
    const uint32_t value = 0xa1b2c3d4;
    for (unsigned size = 1; size <= 4; size *= 2) {
        SHARED[0] = size;
        SHARED[1] = size == 4 ? value : value & ((1U << 8 * size) - 1);
        port_out(size, PORT, value);
    }
    CHECK_EQ(SHARED[2], 3);
}

TLFS_PROGRAM_TEST(TL0623, .message = message, .prepare = prepare)

REGISTER_TLFS_TEST(TL0623, test,
                   "OUT of each size reports the port, the size and the value",
                   TLFS_SPEC_V6_0B, "8.9");
