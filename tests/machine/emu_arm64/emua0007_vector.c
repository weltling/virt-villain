/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUA0007: SIMD loads and stores.
 *
 * DDI0487 sections C3.2.14, C3.2.15 and D24.2.46: a load into a SIMD register
 * clears its unused upper bits, and the abort has no description. Compilers use
 * these forms for copies. They work as on RAM or raise a fault without effects,
 * and must not end the VM.
 */
#include "machine/emu.h"

static test_result_t vector(void *context)
{
    (void)context;
    const uint64_t value = UINT64_C(0xf1e2d3c4b5a69780);
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    const struct emu_operand *block = &device.block;
    failures += EMU_TRY(&device, &device.byte, value, "ldr b0, [x1]");
    failures += EMU_TRY(&device, &device.byte, value, "ldr h0, [x1]");
    failures += EMU_TRY(&device, block, value, "ldr s0, [x1]");
    failures += EMU_TRY(&device, block, value, "ldr d0, [x1]");
    failures += EMU_TRY(&device, block, value, "ldr q0, [x1]");
    failures += EMU_TRY(&device, block, value, "ldp d0, d1, [x1]");
    failures += EMU_TRY(&device, block, value, "ld1 {v0.4s}, [x1]");
    failures += EMU_TRY(&device, block, value, "ld1r {v0.4s}, [x1]");
    failures += EMU_TRY(&device, &device.byte, value, "str b0, [x1]");
    failures += EMU_TRY(&device, block, value, "str s0, [x1]");
    failures += EMU_TRY(&device, block, value, "str d0, [x1]");
    failures += EMU_TRY(&device, block, value, "str q0, [x1]");
    failures += EMU_TRY(&device, block, value, "st1 {v0.s}[1], [x1]");
    failures += EMU_CHECK(&device, &device.dword, value, "ldr w0, [x1]");
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUA0007, vector, "SIMD accesses to a device do not end the VM",
                      MACHINE_ARM_ARM, "C3.2.14");
