/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0003: MOVZX, MOVSX and MOVSXD from a device.
 *
 * SDM volume 2: MOVZX fills the upper bits of the destination with zeros and
 * MOVSX and MOVSXD copy the sign into them. The bits above a DWORD destination
 * become zero in all forms. No writable word of the device reaches bit 15, so
 * the negative word comes from its configuration header.
 */
#include "machine/emu.h"

static test_result_t extend(void *context)
{
    (void)context;
    static const uint8_t bytes[] = {0x00, 0x7f, 0x80, 0xff};
    static const uint32_t dwords[] = {0, 0x7fffffff, 0x80000000, 0xffffffff};
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    for (size_t i = 0; i < sizeof(bytes); ++i) {
        failures += EMU_CHECK(&device, &device.byte, bytes[i], "movzx ax, byte ptr [rdi]");
        failures += EMU_CHECK(&device, &device.byte, bytes[i], "movzx eax, byte ptr [rdi]");
        failures += EMU_CHECK(&device, &device.byte, bytes[i], "movzx r13, byte ptr [rdi]");
        failures += EMU_CHECK(&device, &device.byte, bytes[i], "movsx ax, byte ptr [rdi]");
        failures += EMU_CHECK(&device, &device.byte, bytes[i], "movsx eax, byte ptr [rdi]");
        failures += EMU_CHECK(&device, &device.byte, bytes[i], "movsx r13, byte ptr [rdi]");
    }
    int negative = emu_negative_word(&device);
    if (negative < 0)
        printf(RIG_TAG "-note no word of the configuration header has bit 15 set\n");
    for (int i = 0; i < (negative < 0 ? 1 : 2); ++i) {
        unsigned offset = i ? (unsigned)negative : 0;
        struct emu_operand word = emu_header(&device, offset & ~3u, 1);
        device.regs.rdi = EMU_AT(offset & 3);
        failures += EMU_CHECK(&device, &word, 0, "movzx eax, word ptr [rdi]");
        failures += EMU_CHECK(&device, &word, 0, "movzx r13, word ptr [rdi]");
        failures += EMU_CHECK(&device, &word, 0, "movsx eax, word ptr [rdi]");
        failures += EMU_CHECK(&device, &word, 0, "movsx r13, word ptr [rdi]");
    }
    device.regs.rdi = EMU_OPERAND;
    for (size_t i = 0; i < sizeof(dwords) / sizeof(dwords[0]); ++i)
        failures += EMU_CHECK(&device, &device.dword, dwords[i], "movsxd rax, dword ptr [rdi]");
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0003, extend, "MOVZX, MOVSX and MOVSXD extend a value from a device",
                      MACHINE_SDM_2, "MOVZX, MOVSX/MOVSXD");
