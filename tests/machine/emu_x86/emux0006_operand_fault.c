/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0006: A page fault on the other operand leaves the registers intact.
 *
 * SDM volume 3, section 7.6: a fault reports the state from before the
 * instruction, so the program can restart it. MOVS from a device reaches its
 * destination only inside the emulator, which has to raise the page fault with
 * the right address and error code and must not advance RSI and RDI.
 */
#include <sys/mman.h>
#include "machine/emu.h"

static test_result_t operand_fault(void *context)
{
    (void)context;
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    const struct emu_operand *byte = &device.byte, *dword = &device.dword, *qword = &device.qword;
    uint64_t guard = (uintptr_t)device.guard;
    /* The page before the configuration space is plain RAM. */
    uint64_t read_only = (uintptr_t)device.config - EMU_PAGE;
    if (mprotect((void *)(uintptr_t)read_only, EMU_PAGE, PROT_READ) < 0)
        TINFRA("cannot make a page read only");
    device.regs.rsi = EMU_OPERAND;
    device.regs.rdi = guard + 8;
    failures += EMU_CHECK(&device, byte, 0xa5, "movsb");
    failures += EMU_CHECK(&device, dword, 0xf1e2d3c4, "movsd");
    failures += EMU_CHECK(&device, qword, 0xf1e2d3c4b5a69780, "movsq");
    device.regs.rdi = read_only + 8;
    failures += EMU_CHECK(&device, dword, 0xf1e2d3c4, "movsd");
    /* Only the second half of the other operand is missing. */
    device.regs.rdi = guard - 2;
    failures += EMU_CHECK(&device, dword, 0xf1e2d3c4, "cmpsd");
    device.regs.rsi = guard + 8;
    device.regs.rdi = EMU_OPERAND;
    failures += EMU_CHECK(&device, dword, 0xf1e2d3c4, "movsd");
    device.regs.rsi = guard - 2;
    failures += EMU_CHECK(&device, dword, 0xf1e2d3c4, "movsd");
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0006, operand_fault, "A fault on the other operand can be restarted",
                      MACHINE_SDM_3, "7.6");
