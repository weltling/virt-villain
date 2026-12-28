/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 9.4 guarantees that the flush has taken effect on the target VP when the call
 * returns.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0351)
{
    /* Address, ready flag, go flag and result for the loop in user mode. */
    uint64_t block = PAGE(4);
    if (vp == 0) {
        ENABLE_HYPERCALLS();
        store(PAGE(0), MARK(0));
        store(PAGE(1), MARK(1));
        map(0, PAGE(0) | PTE_RW | PTE_USER);
        store(block, WINDOW(0));
    }
    SYNC();
    if (vp == 1) {
        CHECK_EQ(TRY_USER(state, "mov (%%rax), %%rcx\n\t"
                          "mov (%%rcx), %%rdx\n\t"
                          "movq $1, 8(%%rax)\n"
                          "3: pause\n\t"
                          "cmpq $0, 16(%%rax)\n\t"
                          "je 3b\n\t"
                          "mov (%%rcx), %%rdx\n\t"
                          "mov %%rdx, 24(%%rax)", block), 0);
        CHECK_EQ(load(block + 24), MARK(1));
    } else {
        WAIT(load(block + 8));
        map(0, PAGE(1) | PTE_RW | PTE_USER);
        CHECK_EQ(STATUS(flush_space(vp, read_cr3(), 0, 2)), 0);
        store(block + 16, 1);
    }
    SYNC();
}

TLFS_PROGRAM_TEST(TL0351, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH, .user = true)

REGISTER_TLFS_TEST(TL0351, test,
                   "Flush reaches a VP that runs user code",
                   TLFS_SPEC_V6_0B, "9.4");
