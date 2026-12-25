/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0017: Shifts and rotates of a device operand.
 *
 * SDM volume 2, SAL and RCL: the count is taken modulo 32, or modulo 64 for a
 * QWORD, and a count of 0 changes no flag. OF is defined only for a count of 1,
 * and shifts leave AF undefined. RCL and RCR rotate through CF.
 */
#include "machine/emu.h"

#define COUNTED(operand, name, size, count, undefined) \
    EMU_CHECK_FLAGS(device, operand, UINT64_C(0xf1e2d3c4b5a69785), undefined, \
                    name " " size " ptr [rdi], " count)
#define COUNTS(operand, name, size) ( \
    COUNTED(operand, name, size, "1", EMU_AF) + \
    COUNTED(operand, name, size, "3", EMU_AF | EMU_OF) + \
    by_register(device, EMU_CASE(device, operand, UINT64_C(0xf1e2d3c4b5a69785), \
                                 name " " size " ptr [rdi], cl")))
#define SIZES(name) ( \
    COUNTS(&device->byte, name, "byte") + COUNTS(&device->byte, name, "word") + \
    COUNTS(&device->dword, name, "dword") + COUNTS(&device->qword, name, "qword"))
#define DOUBLE(operand, name, size, a) ( \
    COUNTED(operand, name, size, a ", 1", EMU_AF) + \
    COUNTED(operand, name, size, a ", 7", EMU_AF | EMU_OF) + \
    by_register(device, EMU_CASE(device, operand, UINT64_C(0xf1e2d3c4b5a69785), \
                                 name " " size " ptr [rdi], " a ", cl")))

static unsigned by_register(struct emu_device *device, struct emu_case test)
{
    static const uint8_t counts[] = {0, 1, 5, 7, 64, 65};
    unsigned failures = 0;
    for (size_t i = 0; i < sizeof(counts); ++i) {
        test.regs.rcx = UINT64_C(0xa1b2c3d4e5f60700) | counts[i];
        test.undefined = !(counts[i] & 63) ? 0 : (counts[i] & 63) == 1 ? EMU_AF : EMU_AF | EMU_OF;
        failures += emu_compare(device, &test, NULL);
    }
    return failures;
}

static test_result_t shift(void *context)
{
    (void)context;
    struct emu_device opened, *device = &opened;
    unsigned failures = 0;
    EMU_OPEN(device);
    for (int carry = 0; carry < 2; ++carry) {
        device->regs.flags = carry ? EMU_CF | EMU_ZF : 0;
        failures += SIZES("rol");
        failures += SIZES("ror");
        failures += SIZES("rcl");
        failures += SIZES("rcr");
        failures += SIZES("shl");
        failures += SIZES("shr");
        failures += SIZES("sar");
    }
    failures += DOUBLE(&device->byte, "shld", "word", "dx");
    failures += DOUBLE(&device->dword, "shld", "dword", "edx");
    failures += DOUBLE(&device->qword, "shld", "qword", "rdx");
    failures += DOUBLE(&device->byte, "shrd", "word", "dx");
    failures += DOUBLE(&device->dword, "shrd", "dword", "edx");
    failures += DOUBLE(&device->qword, "shrd", "qword", "rdx");
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0017, shift, "Shifts and rotates change a device",
                      MACHINE_SDM_2, "SAL/SAR/SHL/SHR, RCL/RCR/ROL/ROR, SHLD, SHRD");
