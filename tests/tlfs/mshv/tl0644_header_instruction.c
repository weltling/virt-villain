/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 13.2 defines the header of the intercept messages. */
#include "tlfs/parent.h"

enum { PORT = 0x90, LEAF = 0x80000002, UNKNOWN_MSR = 0x12345 };

static test_result_t prepare(struct tlfs_parent *parent)
{
    PARENT_EQ(parent_intercept(parent, INTERCEPT_IO_PORT, ACCESS_READ | ACCESS_WRITE, PORT), 0);
    PARENT_EQ(parent_intercept(parent, INTERCEPT_CPUID, ACCESS_EXECUTE, LEAF), 0);
    PARENT_EQ(parent_intercept(parent, INTERCEPT_MSR, ACCESS_READ | ACCESS_WRITE, 0), 0);
    return TEST_PASS;
}

static test_result_t message(struct tlfs_parent *parent, unsigned vp,
                             const struct parent_message *message)
{
    volatile uint64_t *shared = parent->data->shared;
    PARENT_EQ(message->type, shared[0]);
    PARENT_EQ(INSTRUCTION_LENGTH(message), shared[1]);
    PARENT_EQ(message->header.intercept_access_type, shared[2]);
    ++shared[3];
    return parent_skip(parent, vp, message);
}

TLFS_GUEST(TL0644)
{
#define EXPECT_MESSAGE(type, length, access, instruction, ...) do { \
        SHARED[0] = (type); \
        SHARED[1] = (length); \
        SHARED[2] = (access); \
        __asm__ volatile (instruction : __VA_ARGS__); \
    } while (0)
        enum { READ, WRITE, EXECUTE };
        uint32_t eax, ecx, edx;
        EXPECT_MESSAGE(MESSAGE_IO_PORT, 2, READ, "inb $0x90, %%al", "=a"(eax));
        EXPECT_MESSAGE(MESSAGE_IO_PORT, 1, READ, "inb %%dx, %%al", "=a"(eax) : "d"(PORT));
        EXPECT_MESSAGE(MESSAGE_IO_PORT, 1, WRITE, "outb %%al, %%dx", : "a"(0), "d"(PORT));
        /* A redundant REX prefix and a segment override. */
        EXPECT_MESSAGE(MESSAGE_IO_PORT, 3, READ, ".byte 0x48, 0xe4, 0x90", "=a"(eax));
        EXPECT_MESSAGE(MESSAGE_IO_PORT, 4, WRITE, ".byte 0x3e, 0x3e, 0xe6, 0x90", : "a"(0));
        EXPECT_MESSAGE(MESSAGE_CPUID, 2, EXECUTE, "cpuid", "=a"(eax), "=c"(ecx), "=d"(edx)
                       : "a"(LEAF) : "rbx");
        EXPECT_MESSAGE(MESSAGE_CPUID, 4, EXECUTE, ".byte 0x3e, 0x3e; cpuid",
                       "=a"(eax), "=c"(ecx), "=d"(edx) : "a"(LEAF) : "rbx");
        EXPECT_MESSAGE(MESSAGE_MSR, 2, READ, "rdmsr", "=a"(eax), "=d"(edx) : "c"(UNKNOWN_MSR));
        EXPECT_MESSAGE(MESSAGE_MSR, 2, WRITE, "wrmsr", : "a"(0), "d"(0), "c"(UNKNOWN_MSR));
        CHECK_EQ(SHARED[3], 9);
}

TLFS_PROGRAM_TEST(TL0644, .message = message, .prepare = prepare)

REGISTER_TLFS_TEST(TL0644, test,
                   "Header reports the length and the access type of each instruction",
                   TLFS_SPEC_V6_0B, "13.2");
