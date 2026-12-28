/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.11 maps the guest state fields of the enlightened VMCS. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1222)
{
    uint64_t rsp, flags;
    /* PUSHFQ needs the stack below the red zone. */
    __asm__ volatile ("lea -128(%%rsp), %%rsp; pushfq; pop %1; lea 128(%%rsp), %%rsp;"
                      "mov %%rsp, %0" : "=r"(rsp), "=r"(flags));
    NESTED_CALL(rsp);
    NESTED_CALL(flags);
}

TLFS_GUEST(TL1222)
{
    SETUP_NESTED(TL1222);
    uint64_t rsp = vmcs->guest_rsp;
    /* DF is clear for compiled code. ID, AC and IOPL have no effect here. */
    vmcs->guest_rflags = 0x243002;
    CHECK_EQ(try_enter(state, vmcs), 0);
    CHECK_EQ(vmcs->exit_reason, EXIT_VMCALL);
    CHECK_LE(state->nested[NESTED_RAX], rsp);
    CHECK_GE(state->nested[NESTED_RAX] + 256, rsp);
    SKIP_INSTRUCTION(vmcs);
    EXPECT_EXIT(vmcs, EXIT_VMCALL);
    CHECK_EQ(state->nested[NESTED_RAX] & 0x243002, 0x243002);
    CHECK_EQ(vmcs->guest_rflags & 0x243002, 0x243002);
}

TLFS_PROGRAM_TEST(TL1222, .nested = true, .privileges = TLFS_ACCESS_APIC)

REGISTER_TLFS_TEST(TL1222, test,
                   "Guest RIP, RSP and RFLAGS fields reach the nested guest",
                   TLFS_SPEC_V6_0B, "16.11");
