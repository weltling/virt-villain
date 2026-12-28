/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.7.2 maps the third part of the input block of a 32 bit caller to XMM0. */
#include "tlfs/program.h"

TLFS_GUEST(TL0391)
{
    ENABLE_HYPERCALLS();
    /* XMM0 holds the processor mask, so the result shows that the call uses it. */
    for (uint64_t mask = 1; mask < 4; mask <<= 1) {
        store(PAGE(2), mask);
        store(PAGE(2) + 8, 0);
        store(PAGE(0), MARK(0));
        store(PAGE(1), MARK(1));
        map(0, PAGE(0) | PTE_RW);
        invlpg(WINDOW(0));
        CHECK_EQ(load(WINDOW(0)), MARK(0));
        map(0, PAGE(1) | PTE_RW);
        __asm__ volatile ("movdqu (%0), %%xmm0" :: "r"(PAGE(2)) : "memory");
        state->regs32[REG32_EAX] = CALL_FLUSH_SPACE | CALL_FAST;
        state->regs32[REG32_EDX] = 0;
        state->regs32[REG32_EBX] = 0;
        state->regs32[REG32_ECX] = (uint32_t)read_cr3();
        state->regs32[REG32_ESI] = 0;
        state->regs32[REG32_EDI] = 0;
        hypercall32(state, 0);
        CHECK_EQ(state->regs32[REG32_EAX] & 0xffff, 0);
        if (mask == 1)
            CHECK_EQ(load(WINDOW(0)), MARK(1));
    }
}

TLFS_PROGRAM_TEST(TL0391, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH,
                  .features = TLFS_FEATURE_XMM_INPUT)

REGISTER_TLFS_TEST(TL0391, test,
                   "XMM input from compatibility mode uses the x86 mapping",
                   TLFS_SPEC_V6_0B, "3.7.2");
