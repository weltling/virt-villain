/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0026: Redundant prefixes and the limit of 15 bytes.
 *
 * SDM volume 2, sections 2.1.1 and 2.2.1: segment prefixes without effect may
 * repeat, a REX prefix counts only directly before the opcode and REX.W wins
 * over 66h. SDM volume 3, section 7.15: an instruction of more than 15 bytes
 * raises a general protection fault. LOCK on MOV is an invalid opcode.
 */
#include "machine/emu.h"

#define VALUE UINT64_C(0xf1e2d3c4b5a69780)

static test_result_t prefixes(void *context)
{
    (void)context;
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    const struct emu_operand *byte = &device.byte, *dword = &device.dword, *qword = &device.qword;
    failures += EMU_CHECK(&device, dword, VALUE, ".fill 1, 1, 0x3e; mov eax, [rdi]");
    failures += EMU_CHECK(&device, dword, VALUE, ".fill 5, 1, 0x3e; mov eax, [rdi]");
    failures += EMU_CHECK(&device, dword, VALUE, ".fill 13, 1, 0x3e; mov eax, [rdi]");
    failures += EMU_CHECK(&device, dword, VALUE, ".fill 14, 1, 0x3e; mov eax, [rdi]");
    failures += EMU_CHECK(&device, dword, 0, ".fill 9, 1, 0x2e; mov dword ptr [rdi], 0x89abcdef");
    failures += EMU_CHECK(&device, byte, VALUE, ".byte 0x66, 0x66, 0x66, 0x8b, 0x07");
    failures += EMU_CHECK(&device, byte, VALUE, ".byte 0x48, 0x66, 0x8b, 0x07");
    failures += EMU_CHECK(&device, dword, VALUE, ".byte 0x44, 0x3e, 0x8b, 0x07");
    failures += EMU_CHECK(&device, qword, VALUE, ".byte 0x66, 0x48, 0x8b, 0x07");
    failures += EMU_CHECK(&device, dword, VALUE, ".byte 0x40, 0x8b, 0x07");
    failures += EMU_CHECK(&device, dword, VALUE, ".byte 0xf0, 0x8b, 0x07");
    device.regs.rcx = 3;
    failures += EMU_CHECK(&device, &device.block, 0, ".byte 0xf3, 0x3e; stosd");
    failures += EMU_CHECK(&device, &device.block, 0, ".byte 0x3e, 0xf3; movsd");
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0026, prefixes, "Redundant prefixes and the length limit are kept",
                      MACHINE_SDM_2, "2.1.1");
