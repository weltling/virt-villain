/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.7 treats a caller as 64 bit only when EFER.LMA and CS.L are both set. */
#include "tlfs/program.h"

TLFS_GUEST(TL0159)
{
    enum { CALL_UNASSIGNED = 0x0005 };
    ENABLE_HYPERCALLS();
    state->regs32[REG32_EAX] = CALL_SPIN_WAIT | CALL_FAST;
    state->regs32[REG32_ECX] = 1;
    hypercall32(state, 0);
    CHECK_EQ(state->regs32[REG32_EAX] & 0xffff, 0);
    state->regs32[REG32_EAX] = CALL_UNASSIGNED;
    state->regs32[REG32_EDX] = 0;
    hypercall32(state, 0);
    CHECK_EQ(state->regs32[REG32_EAX] & 0xffff, INVALID_CODE);
    /* The upper half in EDX holds the rep count, which must be zero for a simple call. */
    state->regs32[REG32_EAX] = CALL_SPIN_WAIT | CALL_FAST;
    state->regs32[REG32_EDX] = 1;
    hypercall32(state, 0);
    CHECK_EQ(state->regs32[REG32_EAX] & 0xffff, INVALID_INPUT);
    store(PAGE(0), MARK(0));
    store(PAGE(1), MARK(1));
    map(0, PAGE(0) | PTE_RW);
    CHECK_EQ(load(WINDOW(0)), MARK(0));
    map(0, PAGE(1) | PTE_RW);
    flush_input(vp, read_cr3(), 0, 1);
    state->regs32[REG32_EAX] = CALL_FLUSH_SPACE;
    state->regs32[REG32_EDX] = 0;
    state->regs32[REG32_ECX] = (uint32_t)INPUT(vp);
    hypercall32(state, 0);
    CHECK_EQ(state->regs32[REG32_EAX] & 0xffff, 0);
    CHECK_EQ(load(WINDOW(0)), MARK(1));
}

TLFS_PROGRAM_TEST(TL0159, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH | TLFS_CALL_SPIN_WAIT)

REGISTER_TLFS_TEST(TL0159, test, "Compatibility mode caller uses the x86 register mapping",
                   TLFS_SPEC_V6_0B, "3.7");
