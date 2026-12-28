/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.7 maps the registers of a 32 bit caller to EDX:EAX, EBX:ECX and EDI:ESI. */
#include "tlfs/program.h"

TLFS_GUEST(TL0382)
{
    ENABLE_HYPERCALLS();
    apic_enable();
    state->regs32[REG32_EAX] = CALL_IPI | CALL_FAST;
    state->regs32[REG32_ECX] = VECTOR_A;
    state->regs32[REG32_ESI] = 1;
    hypercall32(state, 0);
    CHECK_EQ(state->regs32[REG32_EAX] & 0xffff, 0);
    EXPECT_INTERRUPTS(1);
    CHECK_EQ(state->vectors[0], VECTOR_A);
}

TLFS_PROGRAM_TEST(TL0382, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_CLUSTER_IPI)

REGISTER_TLFS_TEST(TL0382, test,
                   "Cluster IPI takes fast input from compatibility mode",
                   TLFS_SPEC_V6_0B, "3.7");
