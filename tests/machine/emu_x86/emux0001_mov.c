/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0001: MOV between a register and a device in every size.
 *
 * SDM volume 2, MOV: a byte or word result leaves the other bits of the
 * register alone, and a DWORD result clears the upper half. Without a REX
 * prefix registers 4 to 7 of a byte operand are AH, CH, DH and BH. With one
 * they are SPL, BPL, SIL and DIL.
 */
#include "machine/emu.h"

static test_result_t mov(void *context)
{
    (void)context;
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    const struct emu_operand *byte = &device.byte, *dword = &device.dword, *qword = &device.qword;
    failures += EMU_CHECK(&device, byte, 0xa5, "mov al, [rdi]");
    failures += EMU_CHECK(&device, byte, 0xa5, "mov ah, [rdi]");
    failures += EMU_CHECK(&device, byte, 0xa5, "mov ch, [rdi]");
    failures += EMU_CHECK(&device, byte, 0xa5, "mov dh, [rdi]");
    failures += EMU_CHECK(&device, byte, 0xa5, "mov bh, [rdi]");
    failures += EMU_CHECK(&device, byte, 0xa5, "mov bpl, [rdi]");
    failures += EMU_CHECK(&device, byte, 0xa5, "mov sil, [rdi]");
    failures += EMU_CHECK(&device, byte, 0xa5, "mov r9b, [rdi]");
    failures += EMU_CHECK(&device, byte, 0xa5, "mov ax, [rdi]");
    failures += EMU_CHECK(&device, byte, 0xa5, "mov r10w, [rdi]");
    failures += EMU_CHECK(&device, dword, 0xf1e2d3c4, "mov eax, [rdi]");
    failures += EMU_CHECK(&device, dword, 0xf1e2d3c4, "mov r11d, [rdi]");
    failures += EMU_CHECK(&device, qword, 0xf1e2d3c4b5a69780, "mov rax, [rdi]");
    failures += EMU_CHECK(&device, qword, 0xf1e2d3c4b5a69780, "mov r12, [rdi]");

    failures += EMU_CHECK(&device, byte, 0, "mov [rdi], al");
    failures += EMU_CHECK(&device, byte, 0, "mov [rdi], ah");
    failures += EMU_CHECK(&device, byte, 0, "mov [rdi], ch");
    failures += EMU_CHECK(&device, byte, 0, "mov [rdi], dh");
    failures += EMU_CHECK(&device, byte, 0, "mov [rdi], bh");
    failures += EMU_CHECK(&device, byte, 0, "mov [rdi], bpl");
    failures += EMU_CHECK(&device, byte, 0x5a, "mov [rdi], sil");
    failures += EMU_CHECK(&device, byte, 0, "mov [rdi], r9b");
    failures += EMU_CHECK(&device, byte, 0, "mov [rdi], ax");
    failures += EMU_CHECK(&device, byte, 0, "mov [rdi], r10w");
    failures += EMU_CHECK(&device, dword, 0, "mov [rdi], eax");
    failures += EMU_CHECK(&device, dword, 0, "mov [rdi], r11d");
    failures += EMU_CHECK(&device, qword, 0, "mov [rdi], rax");
    failures += EMU_CHECK(&device, qword, 0, "mov [rdi], r12");
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0001, mov, "MOV reads and writes a device in every size",
                      MACHINE_SDM_2, "MOV");
