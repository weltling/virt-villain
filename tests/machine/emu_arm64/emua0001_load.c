/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUA0001: Loads from a device in every size.
 *
 * DDI0487 section C3.2.1: LDRB and LDRH clear the upper bits of the register,
 * LDRSB, LDRSH and LDRSW copy the sign into them, and every load into a W
 * register clears the upper half of the X register, after a sign extension as
 * well. The abort describes the size, the extension and the register, and the
 * hypervisor has to apply all of them.
 */
#include "machine/emu.h"

static test_result_t load(void *context)
{
    (void)context;
    static const uint64_t values[] = {0, UINT64_C(0x7f7f7f7f7f7f7f7c),
                                      UINT64_C(0x8080808080808080), UINT64_MAX};
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); ++i) {
        failures += EMU_CHECK(&device, &device.byte, values[i], "ldrb w0, [x1]");
        failures += EMU_CHECK(&device, &device.byte, values[i], "ldrsb w0, [x1]");
        failures += EMU_CHECK(&device, &device.byte, values[i], "ldrsb x0, [x1]");
        failures += EMU_CHECK(&device, &device.byte, values[i], "ldrh w0, [x1]");
        failures += EMU_CHECK(&device, &device.dword, values[i], "ldr w0, [x1]");
        failures += EMU_CHECK(&device, &device.dword, values[i], "ldr w30, [x1]");
        failures += EMU_CHECK(&device, &device.dword, values[i], "ldrsw x0, [x1]");
        failures += EMU_CHECK(&device, &device.qword, values[i], "ldr x0, [x1]");
    }
    /* No writable halfword of the device reaches bit 15, so read one from the header. */
    int negative = emu_negative_word(&device);
    if (negative < 0) {
        printf(RIG_TAG "-note no halfword of the configuration header has bit 15 set\n");
        return failures ? TEST_FAIL : TEST_PASS;
    }
    struct emu_operand half = emu_header(&device, (unsigned)negative & ~3u, 1);
    if (negative & 2) {
        failures += EMU_CHECK(&device, &half, 0, "ldrh w0, [x1, #2]");
        failures += EMU_CHECK(&device, &half, 0, "ldrsh w0, [x1, #2]");
        failures += EMU_CHECK(&device, &half, 0, "ldrsh x0, [x1, #2]");
    } else {
        failures += EMU_CHECK(&device, &half, 0, "ldrh w0, [x1]");
        failures += EMU_CHECK(&device, &half, 0, "ldrsh w0, [x1]");
        failures += EMU_CHECK(&device, &half, 0, "ldrsh x0, [x1]");
    }
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUA0001, load, "Loads extend a device value to the whole register",
                      MACHINE_ARM_ARM, "C3.2.1");
