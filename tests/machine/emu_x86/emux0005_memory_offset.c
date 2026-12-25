/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0005: MOV with the whole device address in the instruction.
 *
 * SDM volume 2, section 2.2.1.4: opcodes A0h to A3h carry an address of 64 bits
 * without a ModR/M byte in 64 bit mode, whatever the operand size. The address
 * size prefix makes it 32 bits.
 */
#include "machine/emu.h"

static test_result_t memory_offset(void *context)
{
    (void)context;
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    const struct {
        const struct emu_operand *operand;
        size_t offset;
        enum emu_patch patch;
        const char *name;
        struct emu_code code;
    } forms[] = {
        {&device.byte, 1, EMU_PATCH_ABS64, "mov al, moffs8", EMU_CODE(".byte 0xa0; .quad 0")},
        {&device.byte, 2, EMU_PATCH_ABS64, "mov ax, moffs16",
         EMU_CODE(".byte 0x66, 0xa1; .quad 0")},
        {&device.dword, 1, EMU_PATCH_ABS64, "mov eax, moffs32", EMU_CODE(".byte 0xa1; .quad 0")},
        {&device.qword, 2, EMU_PATCH_ABS64, "mov rax, moffs64",
         EMU_CODE(".byte 0x48, 0xa1; .quad 0")},
        {&device.byte, 1, EMU_PATCH_ABS64, "mov moffs8, al", EMU_CODE(".byte 0xa2; .quad 0")},
        {&device.byte, 2, EMU_PATCH_ABS64, "mov moffs16, ax",
         EMU_CODE(".byte 0x66, 0xa3; .quad 0")},
        {&device.dword, 1, EMU_PATCH_ABS64, "mov moffs32, eax", EMU_CODE(".byte 0xa3; .quad 0")},
        {&device.qword, 2, EMU_PATCH_ABS64, "mov moffs64, rax",
         EMU_CODE(".byte 0x48, 0xa3; .quad 0")},
        {&device.dword, 2, EMU_PATCH_ABS32, "addr32 mov eax, moffs32",
         EMU_CODE(".byte 0x67, 0xa1; .long 0")},
        {&device.dword, 2, EMU_PATCH_ABS32, "addr32 mov moffs32, eax",
         EMU_CODE(".byte 0x67, 0xa3; .long 0")},
    };
    for (size_t i = 0; i < sizeof(forms) / sizeof(forms[0]); ++i) {
        struct emu_case test = emu_case(&device, forms[i].name, forms[i].code, forms[i].operand,
                                        UINT64_C(0xf1e2d3c4b5a69780));
        test.patch = forms[i].patch;
        test.patch_offset = forms[i].offset;
        failures += emu_compare(&device, &test, NULL);
    }
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0005, memory_offset, "MOV takes a whole 64 bit device address",
                      MACHINE_SDM_2, "2.2.1.4");
