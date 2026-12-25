/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0007: MOVS between RAM and a device and between two device addresses.
 *
 * SDM volume 2, MOVS: one element moves from [RSI] to [RDI] and both registers
 * advance by its size, or go back when DF is 1. The move from one device
 * address to another needs two device accesses for one instruction.
 */
#include "machine/emu.h"

static test_result_t movs(void *context)
{
    (void)context;
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    const struct emu_operand *byte = &device.byte, *dword = &device.dword, *qword = &device.qword;
    struct emu_operand identity = emu_header(&device, 0, 1);
    for (int backward = 0; backward < 2; ++backward) {
        device.regs.flags = backward ? EMU_DF : 0;
        device.regs.rdi = (uintptr_t)device.scratch + 64;
        device.regs.rsi = EMU_OPERAND;
        failures += EMU_CHECK(&device, byte, 0xa5, "movsb");
        failures += EMU_CHECK(&device, byte, 0xa5, "movsw");
        failures += EMU_CHECK(&device, dword, 0xf1e2d3c4, "movsd");
        failures += EMU_CHECK(&device, qword, 0xf1e2d3c4b5a69780, "movsq");
        device.regs.rdi = EMU_OPERAND;
        device.regs.rsi = (uintptr_t)device.scratch + 64;
        failures += EMU_CHECK(&device, byte, 0, "movsb");
        failures += EMU_CHECK(&device, byte, 0, "movsw");
        failures += EMU_CHECK(&device, dword, 0, "movsd");
        failures += EMU_CHECK(&device, qword, 0, "movsq");

        struct emu_case test = EMU_CASE(&device, qword, 0, "movsd");
        test.second = dword;
        test.second_initial = 0xf1e2d3c4;
        test.regs.rsi = EMU_SECOND;
        failures += emu_compare(&device, &test, NULL);
        test = EMU_CASE(&device, byte, 0x5a, "movsb");
        test.second = &identity;
        test.regs.rsi = EMU_SECOND;
        failures += emu_compare(&device, &test, NULL);
    }
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0007, movs, "MOVS moves data from, to and between device addresses",
                      MACHINE_SDM_2, "MOVS/MOVSB/MOVSW/MOVSD/MOVSQ");
