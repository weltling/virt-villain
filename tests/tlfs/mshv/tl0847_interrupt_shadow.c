/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.9 describes the interrupt state register. */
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
    enum { SHADOW = 1 };
    uint64_t interrupt_state;
    PARENT_EQ(message->type, MESSAGE_IO_PORT);
    PARENT_TRY(parent_get(parent, vp, REG_INTERRUPT_STATE, &interrupt_state));
    PARENT_EQ(interrupt_state & SHADOW, parent->data->shared[0]);
    ++parent->data->shared[1];
    return parent_skip(parent, vp, message);
}

TLFS_GUEST(TL0847)
{
    uint16_t ss;
    __asm__ volatile ("mov %%ss, %0" : "=r"(ss));
    port_out(1, PORT, 0);
    SHARED[0] = 1;
    __asm__ volatile ("sti; outb %%al, $0x90; cli" :: "a"(0) : "memory");
    __asm__ volatile ("mov %0, %%ss; outb %%al, $0x90" :: "r"(ss), "a"(0) : "memory");
    CHECK_EQ(SHARED[1], 3);
}

TLFS_PROGRAM_TEST(TL0847, .message = message, .prepare = prepare)

REGISTER_TLFS_TEST(TL0847, test,
                   "Interrupt shadow after STI and MOV SS is reported",
                   TLFS_SPEC_V6_0B, "7.9");
