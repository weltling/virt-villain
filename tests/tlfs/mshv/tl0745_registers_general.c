/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.8 lets the parent read and write the registers of a virtual processor. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)code;
    uint64_t rip;
    for (unsigned i = 1; i < 16; ++i) {
        if (MSHV_RAX + i == MSHV_RSP)
            continue;
        PARENT_TRY(parent_expect(parent, vp, MSHV_RAX + i, DUMP_PATTERN(i)));
        PARENT_TRY(parent_set(parent, vp, MSHV_RAX + i, MARK(i)));
    }
    PARENT_TRY(parent_get(parent, vp, MSHV_RIP, &rip));
    return parent_set(parent, vp, MSHV_RIP, rip + 2);
}

TLFS_GUEST(TL0745)
{
    /* The parent sees DUMP_PATTERN() in each register and replaces it. */
    __asm__ volatile ("lea -128(%%rsp), %%rsp\n\t"
                      "push %%rbx\n\t"
                      "push %%rbp\n\t"
                      "mov %[base], %%r15\n\t"
                      "lea 1(%%r15), %%rcx\n\t"
                      "lea 2(%%r15), %%rdx\n\t"
                      "lea 3(%%r15), %%rbx\n\t"
                      "lea 5(%%r15), %%rbp\n\t"
                      "lea 6(%%r15), %%rsi\n\t"
                      "lea 7(%%r15), %%rdi\n\t"
                      "lea 8(%%r15), %%r8\n\t"
                      "lea 9(%%r15), %%r9\n\t"
                      "lea 10(%%r15), %%r10\n\t"
                      "lea 11(%%r15), %%r11\n\t"
                      "lea 12(%%r15), %%r12\n\t"
                      "lea 13(%%r15), %%r13\n\t"
                      "lea 14(%%r15), %%r14\n\t"
                      "lea 15(%%r15), %%r15\n\t"
                      "mov %[service], %%al\n\t"
                      "out %%al, %[port]\n\t"
                      /* The parent moves RIP over this instruction. */
                      "ud2\n\t"
                      "mov %%rcx, %%gs:%c[dump]\n\t"
                      "mov %%rdx, %%gs:%c[dump] + 8\n\t"
                      "mov %%rbx, %%gs:%c[dump] + 16\n\t"
                      "mov %%rbp, %%gs:%c[dump] + 24\n\t"
                      "mov %%rsi, %%gs:%c[dump] + 32\n\t"
                      "mov %%rdi, %%gs:%c[dump] + 40\n\t"
                      "mov %%r8, %%gs:%c[dump] + 48\n\t"
                      "mov %%r9, %%gs:%c[dump] + 56\n\t"
                      "mov %%r10, %%gs:%c[dump] + 64\n\t"
                      "mov %%r11, %%gs:%c[dump] + 72\n\t"
                      "mov %%r12, %%gs:%c[dump] + 80\n\t"
                      "mov %%r13, %%gs:%c[dump] + 88\n\t"
                      "mov %%r14, %%gs:%c[dump] + 96\n\t"
                      "mov %%r15, %%gs:%c[dump] + 104\n\t"
                      "pop %%rbp\n\t"
                      "pop %%rbx\n\t"
                      "lea 128(%%rsp), %%rsp"
                      :: [base] "i"(DUMP_PATTERN(0)), [service] "i"(TLFS_HOST_PARENT),
                         [port] "i"(TLFS_STATE_HOST_PORT),
                         [dump] "i"(offsetof(struct tlfs_state, dump))
                      : "rax", "rcx", "rdx", "rsi", "rdi", "r8", "r9", "r10", "r11", "r12",
                        "r13", "r14", "r15", "memory", "cc");
    for (unsigned i = 0, name = 1; i < 14; ++i, ++name) {
        if (name == 4)
            ++name;
        CHECK_EQ(state->dump[i], MARK(name));
    }
}

TLFS_PROGRAM_TEST(TL0745, .call = call)

REGISTER_TLFS_TEST(TL0745, test,
                   "General purpose registers pass between the parent and the guest",
                   TLFS_SPEC_V6_0B, "7.8");
