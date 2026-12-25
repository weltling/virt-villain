/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUA0002: Stores to a device in every size.
 *
 * DDI0487 section C3.2.1: a store writes only the bytes of its size, so the
 * registers next to the address keep their values. The upper bits of the source
 * register do not matter.
 */
#include "machine/emu.h"

static test_result_t store(void *context)
{
    (void)context;
    const uint64_t value = UINT64_C(0x5a5a5a5a3c3c3c3c);
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    const struct emu_operand *block = &device.block;
    failures += EMU_CHECK(&device, &device.byte, value, "strb w2, [x1]");
    failures += EMU_CHECK(&device, &device.byte, value, "strh w2, [x1]");
    failures += EMU_CHECK(&device, block, value, "str w2, [x1]");
    failures += EMU_CHECK(&device, block, value, "str w2, [x1, #4]");
    failures += EMU_CHECK(&device, block, value, "str w30, [x1, #8]");
    failures += EMU_CHECK(&device, block, value, "str x2, [x1]");
    failures += EMU_CHECK(&device, block, value, "str x0, [x1, #8]");
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUA0002, store, "Stores change only the addressed bytes of a device",
                      MACHINE_ARM_ARM, "C3.2.1");
