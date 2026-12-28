/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 8.10 gives access to the synthetic MSRs through RDMSR and WRMSR in every
 * mode.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0537)
{
    /* RDMSR and WRMSR, each followed by RET. */
    store32(PAGE(0), 0xc3320f);
    store32(PAGE(1), 0xc3300f);
    wrmsr(MSR_GUEST_OS_ID, OS_ID);
    state->regs32[REG32_ECX] = MSR_GUEST_OS_ID;
    call32(state, PAGE(0), 0);
    CHECK_EQ(state->regs32[REG32_EAX], (uint32_t)OS_ID);
    CHECK_EQ(state->regs32[REG32_EDX], OS_ID >> 32);
    state->regs32[REG32_ECX] = MSR_HYPERCALL;
    state->regs32[REG32_EAX] = TLFS_HYPERCALL_PAGE | ENABLE;
    state->regs32[REG32_EDX] = 0;
    call32(state, PAGE(1), 0);
    CHECK_EQ(rdmsr(MSR_HYPERCALL) & ~UINT64_C(0xffe), TLFS_HYPERCALL_PAGE | ENABLE);
}

TLFS_PROGRAM_TEST(TL0537, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0537, test,
                   "MSR access from compatibility mode reaches the same registers",
                   TLFS_SPEC_V6_0B, "8.10");
