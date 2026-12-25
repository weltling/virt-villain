/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0004: A debugger can step over an instruction that accesses a device.
 *
 * SDM volume 3, section 20.3.1.4: with TF set the CPU raises a debug exception
 * after each instruction, and after each iteration of a repeated string
 * instruction. The CPU does not do this for an instruction that an emulator
 * completes, so the emulator has to raise the exception itself. Without it the
 * next trap comes one instruction late.
 */
#include "machine/emu.h"

#define STEP(text) "pushfq; or dword ptr [rsp], 0x100; popfq; " text "; nop; nop"

static test_result_t single_step(void *context)
{
    (void)context;
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    failures += EMU_CHECK(&device, &device.dword, 0xf1e2d3c4, STEP("mov eax, [rdi]"));
    failures += EMU_CHECK(&device, &device.dword, 0, STEP("mov [rdi], eax"));
    failures += EMU_CHECK(&device, &device.dword, 0, STEP("movsd"));
    failures += EMU_CHECK_FLAGS(&device, &device.dword, 0xf1e2d3c4, EMU_AF,
                                STEP("or dword ptr [rdi], 5"));
    device.regs.rcx = 4;
    failures += EMU_CHECK(&device, &device.block, 0, STEP("rep movsd"));
    failures += EMU_CHECK(&device, &device.block, 0, STEP("rep stosd"));
    device.regs.rcx = 0;
    failures += EMU_CHECK(&device, &device.block, 0, STEP("rep movsd"));
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0004, single_step, "Single stepping stops after a device access",
                      MACHINE_SDM_3, "20.3.1.4");
