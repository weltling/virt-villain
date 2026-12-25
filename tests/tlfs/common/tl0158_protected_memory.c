/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.7 maps the input GPA of a 32 bit caller to EBX:ECX. */
#include "tlfs/program.h"

TLFS_GUEST(TL0158)
{
    ENABLE_HYPERCALLS();
    flush_input(vp, read_cr3(), 0, 1);
    state->regs32[REG32_EAX] = CALL_FLUSH_SPACE;
    state->regs32[REG32_ECX] = (uint32_t)INPUT(vp);
    hypercall32(state, 1);
    CHECK_EQ(state->regs32[REG32_EAX] & 0xffff, 0);
    /* EBX holds the upper half. An address beyond the GPA space must fail. */
    state->regs32[REG32_EAX] = CALL_FLUSH_SPACE;
    state->regs32[REG32_EDX] = 0;
    state->regs32[REG32_EBX] = (uint32_t)(GPA_LIMIT >> 32);
    hypercall32(state, 1);
    CHECK_NE(state->regs32[REG32_EAX] & 0xffff, 0);
}

TLFS_PROGRAM_TEST(TL0158, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0158, test, "Memory based hypercall from 32 bit protected mode succeeds",
                   TLFS_SPEC_V6_0B, "3.7");
