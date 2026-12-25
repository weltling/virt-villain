/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUA0006: Loads and stores of register pairs.
 *
 * DDI0487 sections C3.2.3 and D24.2.46: one instruction moves two registers and
 * its abort has no description. Memory copy routines use these forms. They work
 * as on RAM or raise a fault without effects, and must not end the VM.
 */
#include "machine/emu.h"

static test_result_t pair(void *context)
{
    (void)context;
    const uint64_t value = UINT64_C(0xf1e2d3c4b5a69780);
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    const struct emu_operand *block = &device.block;
    failures += EMU_TRY(&device, block, value, "ldp w0, w2, [x1]");
    failures += EMU_TRY(&device, block, value, "ldp x0, x2, [x1]");
    failures += EMU_TRY(&device, block, value, "ldpsw x0, x2, [x1]");
    failures += EMU_TRY(&device, block, value, "ldnp x0, x2, [x1]");
    failures += EMU_TRY(&device, block, value, "stp w0, w2, [x1]");
    failures += EMU_TRY(&device, block, value, "stp x0, x2, [x1]");
    failures += EMU_TRY(&device, block, value, "stp xzr, xzr, [x1]");
    failures += EMU_TRY(&device, block, value, "stnp x0, x2, [x1]");
    failures += EMU_TRY(&device, block, value, "ldp x0, x2, [x1], #16");
    failures += EMU_CHECK(&device, &device.dword, value, "ldr w0, [x1]");
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUA0006, pair, "Pairs of registers on a device do not end the VM",
                      MACHINE_ARM_ARM, "C3.2.3");
