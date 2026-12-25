/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0018: SSE moves and MOVNTI between registers and a device.
 *
 * SDM volume 2: compilers and memory copy routines use these moves without
 * knowing what they copy. The aligned forms fault on an address that is not
 * aligned to 16 bytes, which the reference in RAM at the same page offset does
 * as well. Moves of 4 and 8 bytes through XMM registers are rare on a device,
 * so an emulator may refuse those.
 */
#include "machine/emu.h"

#define LOAD(name) name " xmm0, [rdi]; movq rax, xmm0; punpckhqdq xmm0, xmm0; movq rcx, xmm0"
#define STORE(name) "movq xmm0, rax; movq xmm1, rcx; punpcklqdq xmm0, xmm1; " name " [rdi], xmm0"

static test_result_t vector_move(void *context)
{
    (void)context;
    const uint64_t value = UINT64_C(0xf1e2d3c4b5a69780);
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    const struct emu_operand *block = &device.block, *dword = &device.dword;
    const struct emu_operand *qword = &device.qword;
    failures += EMU_CHECK(&device, block, value, LOAD("movdqu"));
    failures += EMU_CHECK(&device, block, value, LOAD("movdqa"));
    failures += EMU_CHECK(&device, block, value, LOAD("movups"));
    failures += EMU_CHECK(&device, block, value, LOAD("movaps"));
    failures += EMU_CHECK(&device, block, 0, STORE("movdqu"));
    failures += EMU_CHECK(&device, block, 0, STORE("movdqa"));
    failures += EMU_CHECK(&device, block, 0, STORE("movups"));
    failures += EMU_CHECK(&device, block, 0, STORE("movaps"));
    failures += EMU_CHECK(&device, block, 0, STORE("movntdq"));
    failures += EMU_CHECK(&device, block, 0, STORE("movntps"));
    failures += EMU_CHECK(&device, dword, 0, "movnti [rdi], eax");
    failures += EMU_CHECK(&device, qword, 0, "movnti [rdi], rax");
    failures += EMU_TRY(&device, qword, value, "movq xmm0, qword ptr [rdi]; movq rax, xmm0");
    failures += EMU_TRY(&device, dword, value, "movd xmm0, dword ptr [rdi]; movq rax, xmm0");
    failures += EMU_TRY(&device, qword, 0, "movq xmm0, rax; movq qword ptr [rdi], xmm0");
    failures += EMU_TRY(&device, dword, 0, "movq xmm0, rax; movd dword ptr [rdi], xmm0");
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0018, vector_move, "SSE moves and MOVNTI reach a device",
                      MACHINE_SDM_2, "MOVDQU, MOVDQA, MOVUPS, MOVAPS, MOVNTI");
