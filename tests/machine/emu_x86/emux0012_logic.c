/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0012: AND, OR and XOR with a device as source and destination.
 *
 * SDM volume 2: the instructions clear CF and OF, set SF, ZF and PF from the
 * result and leave AF undefined.
 */
#include "machine/emu.h"

#define CHECK(device, operand, initial, text) \
    EMU_CHECK_FLAGS(device, operand, initial, EMU_AF, text)
#define FORMS(device, operand, initial, name, a, size, constant) ( \
    CHECK(device, operand, initial, name " " size " ptr [rdi], " a) + \
    CHECK(device, operand, initial, name " " a ", " size " ptr [rdi]") + \
    CHECK(device, operand, initial, name " " size " ptr [rdi], 0x35") + \
    CHECK(device, operand, initial, name " " size " ptr [rdi], -0x35") + \
    CHECK(device, operand, initial, name " " size " ptr [rdi], " constant))
#define SIZES(device, initial, name) ( \
    FORMS(device, &(device)->byte, initial, name, "al", "byte", "0x7f") + \
    FORMS(device, &(device)->byte, initial, name, "ax", "word", "0x7ff1") + \
    FORMS(device, &(device)->dword, initial, name, "eax", "dword", "0x7ffffff1") + \
    FORMS(device, &(device)->qword, initial, name, "rax", "qword", "0x7ffffff1"))

static test_result_t logic(void *context)
{
    (void)context;
    static const uint64_t values[] = {
        0, UINT64_C(0x5a5a5a5a5a5a5a5a), UINT64_C(0xa5c3a5c3a5c3a5c3), UINT64_MAX,
    };
    enum { VALUES = sizeof(values) / sizeof(values[0]) };
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    device.regs.flags = EMU_CF | EMU_OF;
    for (unsigned i = 0; i < VALUES * VALUES && failures <= 40; ++i) {
        uint64_t initial = values[i / VALUES];
        device.regs.rax = values[i % VALUES];
        failures += SIZES(&device, initial, "and");
        failures += SIZES(&device, initial, "or");
        failures += SIZES(&device, initial, "xor");
    }
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0012, logic, "AND, OR and XOR change a device and set the flags",
                      MACHINE_SDM_2, "AND, OR, XOR");
