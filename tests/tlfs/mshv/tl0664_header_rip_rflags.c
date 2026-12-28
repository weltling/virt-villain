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
    PARENT_EQ(message->header.rip, parent->data->shared[0]);
    PARENT_EQ(message->header.rflags, parent->data->shared[1]);
    ++parent->data->shared[2];
    return parent_skip(parent, vp, message);
}

TLFS_GUEST(TL0664)
{
    uint64_t rip, flags;
    __asm__ volatile ("lea -128(%%rsp), %%rsp\n\t"
                      "lea 1f(%%rip), %[rip]\n\t"
                      "mov %[rip], %[shared]\n\t"
                      "xor %%eax, %%eax\n\t"
                      "stc\n\t"
                      "pushfq\n\t"
                      "pop %[flags]\n\t"
                      "mov %[flags], 8 + %[shared]\n"
                      "1: outb %%al, $0x90\n\t"
                      "lea 128(%%rsp), %%rsp"
                      : [rip] "=&r"(rip), [flags] "=&r"(flags), [shared] "+o"(SHARED[0])
                      :: "rax", "memory", "cc");
    CHECK_EQ(SHARED[2], 1);
}

TLFS_PROGRAM_TEST(TL0664, .message = message, .prepare = prepare)

REGISTER_TLFS_TEST(TL0664, test,
                   "Header reports RIP of the instruction and RFLAGS before it",
                   TLFS_SPEC_V6_0B, "13.2");
