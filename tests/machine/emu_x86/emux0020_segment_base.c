/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0020: The FS and GS bases take part in a device address.
 *
 * SDM volume 3, section 3.4.4: in 64 bit mode the bases of FS and GS are added
 * to the address and those of CS, DS, ES and SS count as 0. An override of a
 * string instruction applies to [RSI] and never to [RDI].
 */
#include <sys/syscall.h>
#include <unistd.h>
#include "machine/emu.h"

#define SET_GS 0x1001
#define GET_FS 0x1003
#define GS_BASE UINT64_C(0x123456789000)
#define VALUE UINT64_C(0xf1e2d3c4)

static int fs_base(uint64_t *base)
{
    /* FS holds the thread data of the C library, so its base is never 0. */
    return syscall(SYS_arch_prctl, GET_FS, base) < 0 || !*base ||
           syscall(SYS_arch_prctl, SET_GS, GS_BASE) < 0 ? -1 : 0;
}

static test_result_t segment_base(void *context)
{
    (void)context;
    struct emu_device device;
    unsigned failures = 0;
    uint64_t fs = 0;
    EMU_OPEN(&device);
    const struct emu_operand *dword = &device.dword;
    uint64_t scratch = (uintptr_t)device.scratch;
    if (fs_base(&fs) < 0)
        TINFRA("cannot set up the FS and GS bases");
    device.regs.rdi = EMU_OPERAND - fs;
    failures += EMU_CHECK(&device, dword, VALUE, "mov eax, fs:[rdi]");
    failures += EMU_CHECK(&device, dword, 0, "mov fs:[rdi], eax");
    failures += EMU_CHECK(&device, dword, VALUE, "cmp eax, fs:[rdi]");
    device.regs.rdi = EMU_OPERAND - GS_BASE;
    failures += EMU_CHECK(&device, dword, VALUE, "mov eax, gs:[rdi]");
    failures += EMU_CHECK(&device, dword, 0, "mov gs:[rdi], eax");
    device.regs.rcx = 0x100;
    device.regs.rdi = EMU_OPERAND - GS_BASE - 0x408;
    failures += EMU_CHECK(&device, dword, VALUE, "mov eax, gs:[rdi + rcx * 4 + 8]");

    device.regs.rsi = EMU_OPERAND - GS_BASE;
    device.regs.rdi = scratch;
    failures += EMU_CHECK(&device, dword, VALUE, ".byte 0x65; movsd");
    failures += EMU_CHECK(&device, dword, VALUE, ".byte 0x65; lodsd");
    device.regs.rsi = scratch - GS_BASE;
    device.regs.rdi = EMU_OPERAND;
    failures += EMU_CHECK(&device, dword, 0, ".byte 0x65; movsd");
    failures += EMU_CHECK(&device, dword, 0, ".byte 0x65; stosd");
    failures += EMU_CHECK(&device, dword, VALUE, ".byte 0x2e; mov eax, [rdi]");
    failures += EMU_CHECK(&device, dword, VALUE, ".byte 0x3e; mov eax, [rdi]");
    failures += EMU_CHECK(&device, dword, VALUE, ".byte 0x26; mov eax, [rdi]");
    failures += EMU_CHECK(&device, dword, VALUE, ".byte 0x36; mov eax, [rdi]");
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0020, segment_base, "FS and GS bases take part in a device address",
                      MACHINE_SDM_3, "3.4.4");
