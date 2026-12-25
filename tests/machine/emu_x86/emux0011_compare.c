/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0011: CMP and TEST with a device operand.
 *
 * SDM volume 2: CMP sets the flags like SUB and TEST like AND, and neither
 * stores a result. TEST clears CF and OF and leaves AF undefined. The operand
 * may be on either side of CMP, and constants are sign extended.
 */
#include "machine/emu.h"

#define FORMS(device, operand, initial, a, size, constant) ( \
    EMU_CHECK(device, operand, initial, "cmp " size " ptr [rdi], " a) + \
    EMU_CHECK(device, operand, initial, "cmp " a ", " size " ptr [rdi]") + \
    EMU_CHECK(device, operand, initial, "cmp " size " ptr [rdi], 5") + \
    EMU_CHECK(device, operand, initial, "cmp " size " ptr [rdi], -5") + \
    EMU_CHECK(device, operand, initial, "cmp " size " ptr [rdi], " constant) + \
    EMU_CHECK_FLAGS(device, operand, initial, EMU_AF, "test " size " ptr [rdi], " a) + \
    EMU_CHECK_FLAGS(device, operand, initial, EMU_AF, "test " size " ptr [rdi], " constant))

static test_result_t compare(void *context)
{
    (void)context;
    static const uint64_t values[] = {
        0, 5, UINT64_C(0x7fffffff7fffff7f), UINT64_C(0x8000000080000080),
        UINT64_C(0xfffffffffffffffb), UINT64_MAX,
    };
    enum { VALUES = sizeof(values) / sizeof(values[0]) };
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    for (unsigned i = 0; i < VALUES * VALUES && failures <= 40; ++i) {
        uint64_t initial = values[i / VALUES];
        device.regs.rax = values[i % VALUES];
        failures += FORMS(&device, &device.byte, initial, "al", "byte", "0x7f");
        failures += FORMS(&device, &device.byte, initial, "ax", "word", "0x7ff1");
        failures += FORMS(&device, &device.dword, initial, "eax", "dword", "0x7ffffff1");
        failures += FORMS(&device, &device.qword, initial, "rax", "qword", "0x7ffffff1");
    }
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0011, compare, "CMP and TEST set the flags for a device operand",
                      MACHINE_SDM_2, "CMP, TEST");
