/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0031: Multiplication and division by a value from a device.
 *
 * SDM volume 2, DIV and IDIV: a divisor of 0 or a quotient that does not fit
 * raises a divide error and changes no register. With a divisor from a device
 * the emulator divides, and an unchecked division would fault in the host. MUL
 * and IMUL define only CF and OF, and the divisions define no status flag.
 */
#include "machine/emu.h"

#define PRODUCT_UNDEFINED (EMU_SF | EMU_ZF | EMU_AF | EMU_PF)
#define ALL (PRODUCT_UNDEFINED | EMU_CF | EMU_OF)
#define FORMS(name, undefined) ( \
    EMU_CHECK_FLAGS(&device, &device.byte, value, undefined, name " byte ptr [rdi]") + \
    EMU_CHECK_FLAGS(&device, &device.byte, value, undefined, name " word ptr [rdi]") + \
    EMU_CHECK_FLAGS(&device, &device.dword, value, undefined, name " dword ptr [rdi]") + \
    EMU_CHECK_FLAGS(&device, &device.qword, value, undefined, name " qword ptr [rdi]"))

static test_result_t divide(void *context)
{
    (void)context;
    /* The lowest two bits of Message Address stay 0. */
    static const uint64_t factors[] = {0, 4, UINT64_C(0x7fffffff7fffff7c), UINT64_MAX};
    static const uint64_t dividends[][2] = {
        {100, 0}, {UINT64_MAX, 0}, {0, 1}, {UINT64_C(0x8000000080008080), UINT64_MAX},
        {UINT64_C(0xffffffffffffff9c), UINT64_MAX}, {5, UINT64_MAX},
    };
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    for (size_t i = 0; i < sizeof(factors) / sizeof(factors[0]); ++i) {
        uint64_t value = factors[i];
        for (size_t j = 0; j < sizeof(dividends) / sizeof(dividends[0]) && failures <= 40; ++j) {
            device.regs.rax = dividends[j][0];
            device.regs.rdx = dividends[j][1];
            failures += FORMS("mul", PRODUCT_UNDEFINED);
            failures += FORMS("imul", PRODUCT_UNDEFINED);
            failures += FORMS("div", ALL);
            failures += FORMS("idiv", ALL);
        }
        failures += EMU_CHECK_FLAGS(&device, &device.byte, value, PRODUCT_UNDEFINED,
                                    "imul ax, [rdi]");
        failures += EMU_CHECK_FLAGS(&device, &device.dword, value, PRODUCT_UNDEFINED,
                                    "imul eax, [rdi]");
        failures += EMU_CHECK_FLAGS(&device, &device.qword, value, PRODUCT_UNDEFINED,
                                    "imul rax, [rdi], -100");
        failures += EMU_CHECK_FLAGS(&device, &device.dword, value, PRODUCT_UNDEFINED,
                                    "imul eax, [rdi], 0x12345");
    }
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0031, divide, "Division by a device value raises the divide error",
                      MACHINE_SDM_2, "MUL, IMUL, DIV, IDIV");
