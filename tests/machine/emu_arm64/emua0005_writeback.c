/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUA0005: Loads and stores that update their base register.
 *
 * DDI0487 section D24.2.46: a form with writeback has no description of the
 * abort. An emulator can decode the instruction, or the guest gets a fault with
 * the base register unchanged. A guest process can issue these forms on a device
 * that it maps, so they must not end the VM.
 */
#include "machine/emu.h"

static test_result_t writeback(void *context)
{
    (void)context;
    const uint64_t value = UINT64_C(0xf1e2d3c4b5a69780);
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    failures += EMU_TRY(&device, &device.dword, value, "ldr w0, [x1], #4");
    failures += EMU_TRY(&device, &device.block, value, "ldr w0, [x1, #8]!");
    failures += EMU_TRY(&device, &device.dword, value, "str w2, [x1], #-4");
    failures += EMU_TRY(&device, &device.block, value, "str x2, [x1, #8]!");
    failures += EMU_TRY(&device, &device.byte, value, "ldrsb x0, [x1], #1");
    failures += EMU_TRY(&device, &device.byte, value, "strb w2, [x1], #1");
    failures += EMU_CHECK(&device, &device.dword, value, "ldr w0, [x1]");
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUA0005, writeback, "Device accesses with writeback do not end the VM",
                      MACHINE_ARM_ARM, "D24.2.46");
