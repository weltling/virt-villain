/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 13.2 defines the header of the intercept messages. */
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
    PARENT_EQ(message->header.execution_state & (STATE_CR0_AM | STATE_DEBUG_ACTIVE),
              parent->data->shared[0]);
    ++parent->data->shared[1];
    return parent_skip(parent, vp, message);
}

TLFS_GUEST(TL0657)
{
    uint64_t cr0, dr7;
    __asm__ volatile ("mov %%cr0, %0; mov %%dr7, %1" : "=r"(cr0), "=r"(dr7));
    port_out(1, PORT, 0);
    SHARED[0] = STATE_CR0_AM;
    __asm__ volatile ("mov %0, %%cr0" :: "r"(cr0 | 1U << 18));
    port_out(1, PORT, 0);
    __asm__ volatile ("mov %0, %%cr0" :: "r"(cr0));
    /* A data breakpoint that never triggers. */
    SHARED[0] = STATE_DEBUG_ACTIVE;
    __asm__ volatile ("mov %0, %%dr0; mov %1, %%dr7" :: "r"(PAGE(5)), "r"(dr7 | 0x30002));
    port_out(1, PORT, 0);
    __asm__ volatile ("mov %0, %%dr7" :: "r"(dr7));
    CHECK_EQ(SHARED[1], 3);
}

TLFS_PROGRAM_TEST(TL0657, .message = message, .prepare = prepare)

REGISTER_TLFS_TEST(TL0657, test,
                   "Header reports CR0.AM and active debug registers",
                   TLFS_SPEC_V6_0B, "13.2");
