/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0034: A noncanonical second operand raises a general protection fault.
 *
 * SDM volume 3, section 6.3.1: in 64 bit mode an address whose upper bits are
 * not all equal raises a general protection fault, or a stack fault for an
 * access through the stack. The CPU reads the device first, so only the
 * emulator sees the bad destination of MOVS and PUSH.
 */
#include "machine/emu.h"

/* Not canonical with 48 and with 57 bit addresses */
#define NONCANONICAL UINT64_C(0x4000000000000000)

static test_result_t noncanonical(void *context)
{
    (void)context;
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    const struct emu_operand *dword = &device.dword, *qword = &device.qword;
    device.regs.rsi = EMU_OPERAND;
    device.regs.rdi = NONCANONICAL;
    failures += EMU_CHECK(&device, dword, 0xf1e2d3c4, "movsd");
    failures += EMU_CHECK(&device, qword, 0xf1e2d3c4, "movsq");
    failures += EMU_CHECK(&device, dword, 0xf1e2d3c4, "cmpsd");
    device.regs.rcx = 2;
    failures += EMU_CHECK(&device, &device.block, 0xf1e2d3c4, "rep movsd");
    device.regs.rsi = NONCANONICAL;
    device.regs.rdi = EMU_OPERAND;
    failures += EMU_CHECK(&device, dword, 0xf1e2d3c4, "movsd");
    device.regs.rsp = NONCANONICAL;
    failures += EMU_TRY(&device, qword, 0xf1e2d3c4, "push qword ptr [rdi]");
    failures += EMU_CHECK(&device, dword, 0xf1e2d3c4, "mov eax, [rsp]");
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0034, noncanonical, "A noncanonical second operand raises an exception",
                      MACHINE_SDM_3, "6.3.1");
