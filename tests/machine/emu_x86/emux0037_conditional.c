/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0037: CMOVcc and SETcc with a device operand.
 *
 * SDM volume 2: CMOVcc writes the register only when the condition holds, but a
 * DWORD form clears the upper half in both cases. SETcc stores 1 or 0.
 */
#include "machine/emu.h"

#define BOTH(condition) ( \
    EMU_CHECK(&device, &device.byte, value, "cmov" condition " ax, [rdi]") + \
    EMU_CHECK(&device, &device.dword, value, "cmov" condition " eax, [rdi]") + \
    EMU_CHECK(&device, &device.qword, value, "cmov" condition " rax, [rdi]") + \
    EMU_CHECK(&device, &device.byte, value, "set" condition " byte ptr [rdi]"))

static test_result_t conditional(void *context)
{
    (void)context;
    static const uint64_t flags[] = {
        0, EMU_CF, EMU_ZF, EMU_SF, EMU_OF, EMU_SF | EMU_OF, EMU_PF, EMU_ZF | EMU_SF | EMU_OF,
    };
    const uint64_t value = UINT64_C(0xf1e2d3c4b5a69780);
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    for (size_t i = 0; i < sizeof(flags) / sizeof(flags[0]); ++i) {
        device.regs.flags = flags[i];
        failures += BOTH("o") + BOTH("no") + BOTH("b") + BOTH("ae");
        failures += BOTH("e") + BOTH("ne") + BOTH("be") + BOTH("a");
        failures += BOTH("s") + BOTH("ns") + BOTH("p") + BOTH("np");
        failures += BOTH("l") + BOTH("ge") + BOTH("le") + BOTH("g");
    }
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0037, conditional, "CMOVcc and SETcc take a device operand",
                      MACHINE_SDM_2, "CMOVcc, SETcc");
