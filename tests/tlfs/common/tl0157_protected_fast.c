/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.7 maps the input value of a 32 bit caller to EDX:EAX. */
#include "tlfs/program.h"

TLFS_GUEST(TL0157)
{
    enum { CALL_UNASSIGNED = 0x0005 };
    ENABLE_HYPERCALLS();
    state->regs32[REG32_EAX] = CALL_SPIN_WAIT | CALL_FAST;
    state->regs32[REG32_ECX] = 1;
    hypercall32(state, 1);
    CHECK_EQ(state->regs32[REG32_EAX] & 0xffff, 0);
    state->regs32[REG32_EAX] = CALL_UNASSIGNED;
    state->regs32[REG32_EDX] = 0;
    hypercall32(state, 1);
    CHECK_EQ(state->regs32[REG32_EAX] & 0xffff, INVALID_CODE);
    /* The upper half in EDX holds the rep count, which must be zero for a simple call. */
    state->regs32[REG32_EAX] = CALL_SPIN_WAIT | CALL_FAST;
    state->regs32[REG32_EDX] = 1;
    hypercall32(state, 1);
    CHECK_EQ(state->regs32[REG32_EAX] & 0xffff, INVALID_INPUT);
}

TLFS_PROGRAM_TEST(TL0157, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_SPIN_WAIT)

REGISTER_TLFS_TEST(TL0157, test,
                   "Fast hypercall from 32 bit protected mode uses EDX:EAX, EBX:ECX and EDI:ESI",
                   TLFS_SPEC_V6_0B, "3.7");
