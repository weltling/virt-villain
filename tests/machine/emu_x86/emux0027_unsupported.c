/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0027: Rare instructions with a device operand do not end the VM.
 *
 * No emulator covers every instruction. A guest process may use any of them on
 * a device that it maps, so an emulator that gives up must not take the VM
 * down. Each instruction either works as on RAM or raises an invalid opcode
 * exception without any effect. The device must still answer afterwards.
 */
#include <cpuid.h>
#include "machine/emu.h"

static int has_avx2(void)
{
    unsigned eax, ebx, ecx, edx;
    /* OSXSAVE and AVX, then AVX2 */
    return __get_cpuid(1, &eax, &ebx, &ecx, &edx) && (ecx & 0x18000000) == 0x18000000 &&
           __get_cpuid_count(7, 0, &eax, &ebx, &ecx, &edx) && (ebx & 0x20);
}

/* Print the instruction first, so the log names the one that ends the VM. */
#define TRY(operand, initial, undefined_flags, text) ( \
    printf(RIG_TAG "-note next %s\n", text), fflush(stdout), \
    EMU_TRY_FLAGS(&device, operand, initial, undefined_flags, text))

static test_result_t unsupported(void *context)
{
    (void)context;
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    const struct emu_operand *dword = &device.dword, *qword = &device.qword;
    const struct emu_operand *block = &device.block;
    uint64_t value = UINT64_C(0x3ff0000040490fd8);
    failures += TRY(dword, value, 0, "fild dword ptr [rdi]; fistp qword ptr [rsp - 64];"
                    " mov rax, [rsp - 64]");
    failures += TRY(dword, value, 0, "fld dword ptr [rdi]; fstp qword ptr [rsp - 64];"
                    " mov rax, [rsp - 64]");
    failures += TRY(dword, 0x037f, 0, "fldcw [rdi]");
    failures += TRY(dword, 0x1f80, 0, "ldmxcsr [rdi]");
    failures += TRY(dword, 0, 0, "stmxcsr [rdi]");
    failures += TRY(block, value, 0, "pxor xmm0, xmm0; paddd xmm0, [rdi]; movq rax, xmm0");
    failures += TRY(block, value, 0, "pxor xmm0, xmm0; pcmpeqb xmm0, [rdi]; pmovmskb eax, xmm0");
    failures += TRY(qword, value, 0, "cvttsd2si rax, qword ptr [rdi]");
    failures += TRY(dword, value, 0, "cvtsi2sd xmm0, dword ptr [rdi]; movq rax, xmm0");
    failures += TRY(qword, 0, 0, "movq xmm0, rax; movhps [rdi], xmm0");
    failures += TRY(dword, value, 0, "crc32 eax, dword ptr [rdi]");
    failures += TRY(dword, value, 0, "popcnt eax, dword ptr [rdi]");
    failures += TRY(dword, value, EMU_CF | EMU_PF | EMU_AF | EMU_SF | EMU_OF,
                    "bsf eax, dword ptr [rdi]");
    failures += TRY(qword, value, 0, "movbe rax, [rdi]");
    failures += TRY(dword, value, 0, "prefetcht0 [rdi]");
    failures += TRY(dword, value, 0, "clflush [rdi]");
    if (has_avx2()) {
        failures += TRY(block, value, 0, "vmovdqu xmm0, [rdi]; vmovq rax, xmm0; vzeroupper");
        failures += TRY(dword, value, 0, "vpbroadcastd ymm0, [rdi]; vmovd eax, xmm0; vzeroupper");
    }
    failures += EMU_CHECK(&device, dword, 0xf1e2d3c4, "mov eax, [rdi]");
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0027, unsupported, "Rare instructions on a device do not end the VM",
                      MACHINE_SDM_2, "Instruction Set Reference");
