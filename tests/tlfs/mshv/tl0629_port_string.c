/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 13.2 describes how the parent intercepts port accesses. */
#include "tlfs/parent.h"

enum { PORT = 0x90 };

static test_result_t prepare(struct tlfs_parent *parent)
{
    PARENT_EQ(parent_intercept(parent, INTERCEPT_IO_PORT, ACCESS_READ | ACCESS_WRITE, PORT), 0);
    return TEST_PASS;
}

/* The parent ends a repeated instruction with one message. */
static test_result_t message(struct tlfs_parent *parent, unsigned vp,
                             const struct parent_message *message)
{
    enum { REP = 1 << 4 };
    volatile uint64_t *shared = parent->data->shared;
    PARENT_EQ(message->type, MESSAGE_IO_PORT);
    PARENT_EQ(message->io.port_number, PORT);
    PARENT_EQ(message->io.access_info, shared[0]);
    PARENT_EQ(message->header.intercept_access_type, shared[2] ? 0 : 1);
    PARENT_EQ(shared[2] ? message->io.rdi : message->io.rsi, PAGE(0));
    if (message->io.access_info & REP) {
        PARENT_EQ(message->io.rcx, shared[1]);
        PARENT_TRY(parent_set(parent, vp, MSHV_RCX, 0));
    }
    ++shared[3];
    return parent_skip(parent, vp, message);
}

TLFS_GUEST(TL0629)
{
    uint64_t address = PAGE(0), count = 5;
    SHARED[0] = 8 | 1;
    __asm__ volatile ("outsb" : "+S"(address) : "d"(PORT) : "memory");
    SHARED[0] = 8 | 16 | 2;
    SHARED[1] = count;
    address = PAGE(0);
    __asm__ volatile ("rep outsw" : "+S"(address), "+c"(count) : "d"(PORT) : "memory");
    CHECK_EQ(count, 0);
    SHARED[0] = 8 | 4;
    SHARED[2] = 1;
    address = PAGE(0);
    __asm__ volatile ("insl" : "+D"(address) : "d"(PORT) : "memory");
    SHARED[0] = 8 | 16 | 1;
    count = 5;
    address = PAGE(0);
    __asm__ volatile ("rep insb" : "+D"(address), "+c"(count) : "d"(PORT) : "memory");
    CHECK_EQ(count, 0);
    CHECK_EQ(SHARED[3], 4);
}

TLFS_PROGRAM_TEST(TL0629, .message = message, .prepare = prepare)

REGISTER_TLFS_TEST(TL0629, test,
                   "String instructions report the string flag, the prefix and the registers",
                   TLFS_SPEC_V6_0B, "13.2");
