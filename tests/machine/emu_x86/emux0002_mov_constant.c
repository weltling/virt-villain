/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0002: MOV writes constants to a device.
 *
 * SDM volume 2, MOV: a QWORD operand takes a constant of 32 bits that is sign
 * extended to 64 bits. The other sizes take a constant of their own size.
 */
#include "machine/emu.h"

static test_result_t mov_constant(void *context)
{
    (void)context;
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    failures += EMU_CHECK(&device, &device.byte, 0, "mov byte ptr [rdi], 0x80");
    failures += EMU_CHECK(&device, &device.byte, 0, "mov word ptr [rdi], 0x80a5");
    failures += EMU_CHECK(&device, &device.dword, 0, "mov dword ptr [rdi], 0x80000001");
    failures += EMU_CHECK(&device, &device.qword, 0, "mov qword ptr [rdi], 0x7ffffff4");
    failures += EMU_CHECK(&device, &device.qword, 0, "mov qword ptr [rdi], -4");
    failures += EMU_CHECK(&device, &device.qword, 0, "mov qword ptr [rdi], -0x7ffffffc");
    /* The constant follows a displacement. */
    device.regs.rdi = EMU_AT(-0x40);
    failures += EMU_CHECK(&device, &device.byte, 0, "mov byte ptr [rdi + 0x40], 0x5a");
    failures += EMU_CHECK(&device, &device.qword, 0, "mov qword ptr [rdi + 0x40], -0x1234");
    device.regs.rdi = EMU_AT(-0x12345678);
    failures += EMU_CHECK(&device, &device.qword, 0, "mov qword ptr [rdi + 0x12345678], -0x1234");
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0002, mov_constant, "MOV writes constants of every size to a device",
                      MACHINE_SDM_2, "MOV");
