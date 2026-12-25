/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0029: PUSH, POP, CALL and JMP with a device operand.
 *
 * SDM volume 2: PUSH and CALL read the operand and write the stack, POP does
 * the opposite, and CALL and JMP continue at the address from the device. A
 * stack that lies in the device itself is rare, so an emulator may refuse it.
 */
#include "machine/emu.h"

static test_result_t stack_branch(void *context)
{
    (void)context;
    const uint64_t value = UINT64_C(0xf1e2d3c4b5a69780);
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    const struct emu_operand *byte = &device.byte, *qword = &device.qword;
    failures += EMU_CHECK(&device, qword, value, "push qword ptr [rdi]; pop rax");
    failures += EMU_CHECK(&device, qword, 0, "push rax; pop qword ptr [rdi]");
    failures += EMU_CHECK(&device, byte, value, "push word ptr [rdi]; pop ax");
    failures += EMU_CHECK(&device, byte, 0, "push ax; pop word ptr [rdi]");
    /* The device holds the address of byte 16 of the code. */
    uint64_t target = (uintptr_t)device.code + 16;
    failures += EMU_CHECK(&device, qword, target, "call qword ptr [rdi]; .byte 0xeb, 28;"
                          " .balign 16; mov eax, 0x5a5a5a5a; ret; .balign 32; nop");
    failures += EMU_CHECK(&device, qword, target, "jmp qword ptr [rdi]; ud2; .balign 16;"
                          " mov eax, 0x5a5a5a5a");
    device.regs.rsp = EMU_AT(8);
    failures += EMU_TRY(&device, qword, 0, "push rax");
    device.regs.rsp = EMU_OPERAND;
    failures += EMU_TRY(&device, qword, value, "pop rax");
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0029, stack_branch, "PUSH, POP, CALL and JMP take a device operand",
                      MACHINE_SDM_2, "PUSH, POP, CALL, JMP");
