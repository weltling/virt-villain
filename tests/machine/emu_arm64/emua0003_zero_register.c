/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUA0003: The zero register as source and destination of a device access.
 *
 * DDI0487 section D24.2.46: the abort description covers register number 31 as
 * well, which is XZR here. A load into it reads the device and drops the value,
 * as drivers do to acknowledge an interrupt, and a store from it writes 0. There
 * is no 32nd register to access, and SP must not change.
 */
#include "machine/emu.h"

static test_result_t zero_register(void *context)
{
    (void)context;
    const uint64_t value = UINT64_C(0xf1e2d3c4b5a69780);
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    failures += EMU_CHECK(&device, &device.byte, value, "strb wzr, [x1]");
    failures += EMU_CHECK(&device, &device.byte, value, "strh wzr, [x1]");
    failures += EMU_CHECK(&device, &device.dword, value, "str wzr, [x1]");
    failures += EMU_CHECK(&device, &device.qword, value, "str xzr, [x1]");
    failures += EMU_CHECK(&device, &device.byte, value, "ldrb wzr, [x1]");
    failures += EMU_CHECK(&device, &device.byte, value, "ldrsb xzr, [x1]");
    failures += EMU_CHECK(&device, &device.dword, value, "ldr wzr, [x1]");
    failures += EMU_CHECK(&device, &device.dword, value, "ldrsw xzr, [x1]");
    failures += EMU_CHECK(&device, &device.qword, value, "ldr xzr, [x1]");
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUA0003, zero_register, "The zero register works with a device access",
                      MACHINE_ARM_ARM, "D24.2.46");
