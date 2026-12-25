/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0019: Every addressing form reaches the same device register.
 *
 * SDM volume 2, sections 2.1.5 and 2.2.1.6: a base, an index with a scale and a
 * displacement form the address. RSP and R12 as base need a SIB byte, RBP and
 * R13 need a displacement, and without a base the displacement is absolute or
 * relative to the end of the instruction, including its constant.
 */
#include "machine/emu.h"

#define VALUE UINT64_C(0xf1e2d3c4)

static unsigned patched(struct emu_device *device, const char *name, struct emu_code code,
                        enum emu_patch patch, size_t offset)
{
    struct emu_case test = emu_case(device, name, code, &device->dword, VALUE);
    test.patch = patch;
    test.patch_offset = offset;
    return emu_compare(device, &test, NULL);
}

static test_result_t addressing(void *context)
{
    (void)context;
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    const struct emu_operand *dword = &device.dword;
    const struct emu_regs initial = device.regs;
    /* Set the registers of one address, check it and start over. */
#define CHECK(text, ...) \
    (__VA_ARGS__, failures += EMU_CHECK(&device, dword, VALUE, text), device.regs = initial)
    CHECK("mov eax, [rdi + 0x40]", device.regs.rdi = EMU_AT(-0x40));
    CHECK("mov eax, [rdi - 0x40]", device.regs.rdi = EMU_AT(0x40));
    CHECK("mov eax, [rdi + 0x12345678]", device.regs.rdi = EMU_AT(-0x12345678));
    CHECK("mov [rdi - 0x12345678], eax", device.regs.rdi = EMU_AT(0x12345678));
    device.regs.rcx = 0x1000;
    CHECK("mov eax, [rdi + rcx]", device.regs.rdi = EMU_AT(-0x1000));
    device.regs.rcx = 0x1000;
    CHECK("mov eax, [rdi + rcx * 2 + 8]", device.regs.rdi = EMU_AT(-0x2008));
    device.regs.rcx = 0x1000;
    CHECK("mov [rdi + rcx * 4 - 0x1234], eax", device.regs.rdi = EMU_AT(-0x4000 + 0x1234));
    device.regs.rcx = (uint64_t)-16;
    CHECK("mov eax, [rdi + rcx * 8]", device.regs.rdi = EMU_AT(128));
    CHECK("mov eax, [rdi * 1 + 0x10]", device.regs.rdi = EMU_AT(-0x10));
    device.regs.r9 = 3;
    CHECK("mov eax, [r8 + r9 * 8]", device.regs.r8 = EMU_AT(-24));
    device.regs.r12 = 5;
    CHECK("mov eax, [rdi + r12 * 4]", device.regs.rdi = EMU_AT(-20));
    CHECK("mov eax, [rsp + 8]", device.regs.rsp = EMU_AT(-8));
    CHECK("mov eax, [r12]", device.regs.r12 = EMU_OPERAND);
    CHECK("mov eax, [rbp]", device.regs.rbp = EMU_OPERAND);
    CHECK("mov eax, [r13]", device.regs.r13 = EMU_OPERAND);
    device.regs.rcx = 0x100;
    CHECK("add dword ptr [rdi + rcx * 2 + 8], 0x11223344", device.regs.rdi = EMU_AT(-0x208));
    device.regs.rcx = 8;
    CHECK("mov ecx, [rdi + rcx]", device.regs.rdi = EMU_AT(-8));
#undef CHECK
    failures += patched(&device, "mov eax, [disp32]", EMU_CODE(".byte 0x8b, 0x04, 0x25; .long 0"),
                        EMU_PATCH_ABS32, 3);
    failures += patched(&device, "mov eax, [rip + disp32]", EMU_CODE(".byte 0x8b, 0x05; .long 0"),
                        EMU_PATCH_REL32, 2);
    failures += patched(&device, "mov dword ptr [rip + disp32], imm32",
                        EMU_CODE(".byte 0xc7, 0x05; .long 0, 0x89abcdef"), EMU_PATCH_REL32, 2);
    failures += patched(&device, "add dword ptr [rip + disp32], imm8",
                        EMU_CODE(".byte 0x83, 0x05; .long 0; .byte 0x85"), EMU_PATCH_REL32, 2);
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0019, addressing, "Every addressing form reaches a device",
                      MACHINE_SDM_2, "2.1.5");
