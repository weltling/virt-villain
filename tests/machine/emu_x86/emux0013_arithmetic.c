/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0013: Addition and subtraction with a device as source and destination.
 *
 * SDM volume 2: ADD, ADC, SUB, SBB and NEG set all status flags. INC and DEC
 * leave CF alone, and NOT changes no flag. ADC and SBB take CF as input.
 */
#include "machine/emu.h"

#define BINARY(device, operand, initial, name, a, size, constant) ( \
    EMU_CHECK(device, operand, initial, name " " size " ptr [rdi], " a) + \
    EMU_CHECK(device, operand, initial, name " " a ", " size " ptr [rdi]") + \
    EMU_CHECK(device, operand, initial, name " " size " ptr [rdi], -5") + \
    EMU_CHECK(device, operand, initial, name " " size " ptr [rdi], " constant))
#define SIZES(device, initial, name) ( \
    BINARY(device, &(device)->byte, initial, name, "al", "byte", "0x7f") + \
    BINARY(device, &(device)->byte, initial, name, "ax", "word", "0x7ff1") + \
    BINARY(device, &(device)->dword, initial, name, "eax", "dword", "0x7ffffff1") + \
    BINARY(device, &(device)->qword, initial, name, "rax", "qword", "0x7ffffff1"))
#define UNARY(device, initial, name) ( \
    EMU_CHECK(device, &(device)->byte, initial, name " byte ptr [rdi]") + \
    EMU_CHECK(device, &(device)->byte, initial, name " word ptr [rdi]") + \
    EMU_CHECK(device, &(device)->dword, initial, name " dword ptr [rdi]") + \
    EMU_CHECK(device, &(device)->qword, initial, name " qword ptr [rdi]"))

static test_result_t arithmetic(void *context)
{
    (void)context;
    static const uint64_t values[] = {
        0, UINT64_C(0x7fffffff7fffff7f), UINT64_C(0x8000000080000080), UINT64_MAX,
    };
    enum { VALUES = sizeof(values) / sizeof(values[0]) };
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    for (unsigned i = 0; i < 2 * VALUES * VALUES && failures <= 40; ++i) {
        uint64_t initial = values[i / 2 / VALUES];
        device.regs.rax = values[i / 2 % VALUES];
        device.regs.flags = i % 2 ? EMU_CF : 0;
        failures += SIZES(&device, initial, "add");
        failures += SIZES(&device, initial, "adc");
        failures += SIZES(&device, initial, "sub");
        failures += SIZES(&device, initial, "sbb");
        failures += UNARY(&device, initial, "inc");
        failures += UNARY(&device, initial, "dec");
        failures += UNARY(&device, initial, "neg");
        failures += UNARY(&device, initial, "not");
    }
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0013, arithmetic, "Addition and subtraction change a device",
                      MACHINE_SDM_2, "ADD, ADC, SUB, SBB, INC, DEC, NEG, NOT");
