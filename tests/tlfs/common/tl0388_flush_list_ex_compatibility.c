/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.7 maps the registers of a 32 bit caller to EDX:EAX, EBX:ECX and EDI:ESI. */
#include "tlfs/program.h"

TLFS_GUEST(TL0388)
{
    ENABLE_HYPERCALLS();
    store(PAGE(0), MARK(0));
    store(PAGE(1), MARK(1));
    map(0, PAGE(0) | PTE_RW);
    CHECK_EQ(load(WINDOW(0)), MARK(0));
    map(0, PAGE(1) | PTE_RW);
    flush_input_ex(vp, 0, SET_SPARSE, 1, 1);
    store(INPUT(vp) + 40, WINDOW(0));
    state->regs32[REG32_EAX] = (uint32_t)(CALL_FLUSH_LIST_EX | CALL_VARIABLE(1));
    state->regs32[REG32_EDX] = 1;
    state->regs32[REG32_ECX] = (uint32_t)INPUT(vp);
    hypercall32(state, 0);
    CHECK_EQ(state->regs32[REG32_EAX] & 0xffff, 0);
    CHECK_EQ(state->regs32[REG32_EDX] & 0xfff, 1);
    CHECK_EQ(load(WINDOW(0)), MARK(1));
}

TLFS_PROGRAM_TEST(TL0388, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH | TLFS_CALL_EX_MASKS)

REGISTER_TLFS_TEST(TL0388, test,
                   "Ex address list flush takes memory input from compatibility mode",
                   TLFS_SPEC_V6_0B, "3.7");
