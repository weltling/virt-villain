/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0016: BT, BTS, BTR and BTC reach bits outside of the addressed operand.
 *
 * SDM volume 2, BT and section 3.1.1.9: with memory and a register the bit
 * offset is signed and not limited to the operand, so the instruction accesses
 * another DWORD or QWORD before or after the address. A constant offset stays
 * within the operand. CF gets the bit, ZF stays and the other status flags are
 * undefined.
 */
#include "machine/emu.h"

#define UNDEFINED (EMU_OF | EMU_SF | EMU_AF | EMU_PF)
#define CHECK(operand, text) \
    EMU_CHECK_FLAGS(device, operand, UINT64_C(0xf1e2d3c4b5a69780), UNDEFINED, text)
#define FORMS(operand, a, size) ( \
    CHECK(operand, "bt " size " ptr [rdi], " a) + CHECK(operand, "bts " size " ptr [rdi], " a) + \
    CHECK(operand, "btr " size " ptr [rdi], " a) + CHECK(operand, "btc " size " ptr [rdi], " a) + \
    CHECK(operand, "lock bts " size " ptr [rdi], " a))

static unsigned at_offsets(struct emu_device *device)
{
    static const int64_t dword_bits[] = {0, 7, 31, 32, 45, 63, -1, -32, -33, -64};
    static const int64_t qword_bits[] = {0, 63, 64, 100, -1, -64};
    const struct emu_operand *block = &device->block;
    unsigned failures = 0;
    device->regs.rdi = EMU_AT(8);
    for (size_t i = 0; i < sizeof(dword_bits) / sizeof(dword_bits[0]); ++i) {
        /* The upper half of RAX must not matter. */
        device->regs.rax = UINT64_C(0x1234567800000000) | (uint32_t)dword_bits[i];
        failures += FORMS(block, "eax", "dword");
    }
    for (size_t i = 0; i < sizeof(qword_bits) / sizeof(qword_bits[0]); ++i) {
        device->regs.rdi = EMU_AT(qword_bits[i] < 0 ? 8 : 0);
        device->regs.rax = (uint64_t)qword_bits[i];
        failures += FORMS(block, "rax", "qword");
    }
    return failures;
}

static test_result_t bit_test(void *context)
{
    (void)context;
    struct emu_device opened, *device = &opened;
    unsigned failures = 0;
    EMU_OPEN(device);
    device->regs.flags = EMU_ZF;
    failures += FORMS(&device->byte, "3", "word");
    failures += FORMS(&device->dword, "5", "dword");
    /* Constants are taken modulo the size of the operand. */
    failures += FORMS(&device->dword, "37", "dword");
    failures += FORMS(&device->qword, "40", "qword");
    device->regs.rax = 3;
    failures += FORMS(&device->byte, "ax", "word");
    failures += at_offsets(device);
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0016, bit_test, "Bit instructions reach bits around a device operand",
                      MACHINE_SDM_2, "BT, BTS, BTR, BTC");
