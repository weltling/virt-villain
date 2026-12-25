/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.9 lets a hypercall from 32 bit code modify only EDX:EAX. */
#include "tlfs/program.h"

TLFS_GUEST(TL0160)
{
    ENABLE_HYPERCALLS();
    state->regs32[REG32_EAX] = CALL_SPIN_WAIT | CALL_FAST;
    state->regs32[REG32_ECX] = 1;
    state->regs32[REG32_ESI] = 0x5a5a0001;
    state->regs32[REG32_EDI] = 0x5a5a0002;
    hypercall32(state, 1);
    CHECK_EQ(state->regs32[REG32_EAX] & 0xffff, 0);
    CHECK_EQ(state->regs32[REG32_EBX], 0);
    CHECK_EQ(state->regs32[REG32_ECX], 1);
    CHECK_EQ(state->regs32[REG32_ESI], 0x5a5a0001);
    CHECK_EQ(state->regs32[REG32_EDI], 0x5a5a0002);
    CHECK_EQ(state->regs32[REG32_EBP], (uintptr_t)state);
}

TLFS_PROGRAM_TEST(TL0160, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_SPIN_WAIT)

REGISTER_TLFS_TEST(TL0160, test, "32 bit hypercall leaves every register except EDX:EAX unchanged",
                   TLFS_SPEC_V6_0B, "3.9");
