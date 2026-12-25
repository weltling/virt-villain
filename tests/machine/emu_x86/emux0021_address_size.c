/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0021: The address size prefix cuts a device address to 32 bits.
 *
 * SDM volume 2, section 2.1.1 and MOVS: with 67h the sum of base, index and
 * displacement wraps at 4 GiB and the upper halves of the registers do not
 * matter. String instructions then count in ECX and write ESI, EDI and ECX,
 * which clears the upper halves.
 */
#include "machine/emu.h"

#define VALUE UINT64_C(0xf1e2d3c4b5a69780)
#define UPPER (INT64_C(0x1234) << 32)

static test_result_t address_size(void *context)
{
    (void)context;
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    const struct emu_operand *dword = &device.dword, *block = &device.block;
    uint64_t scratch = (uintptr_t)device.scratch;
    device.regs.rdi = EMU_AT(UPPER);
    failures += EMU_CHECK(&device, dword, VALUE, "mov eax, [edi]");
    failures += EMU_CHECK(&device, dword, 0, "mov [edi], eax");
    device.regs.rdi = EMU_AT(0xf0000000);
    device.regs.rcx = 0x10000000 - 0x10;
    failures += EMU_CHECK(&device, dword, VALUE, "mov eax, [edi + ecx + 0x10]");
    failures += EMU_CHECK(&device, dword, 0, "mov [edi + ecx + 0x10], eax");
    device.regs.rdi = EMU_AT(0x80000000);
    failures += EMU_CHECK(&device, dword, VALUE, "mov eax, [edi - 0x80000000]");

    device.regs.rdi = EMU_AT(UPPER);
    device.regs.rsi = scratch + UPPER;
    failures += EMU_CHECK(&device, dword, 0, ".byte 0x67; movsd");
    failures += EMU_CHECK(&device, dword, 0, ".byte 0x67; stosd");
    device.regs.rcx = UINT64_C(0xffffffff00000003);
    failures += EMU_CHECK(&device, block, 0, ".byte 0x67; rep movsd");
    failures += EMU_CHECK(&device, block, 0, ".byte 0x67; rep stosd");
    device.regs.rdi = scratch + UPPER;
    device.regs.rsi = EMU_AT(UPPER);
    failures += EMU_CHECK(&device, block, VALUE, ".byte 0x67; rep movsd");
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0021, address_size, "The address size prefix cuts a device address",
                      MACHINE_SDM_2, "2.1.1");
