/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0033: REP MOVS with overlapping device ranges.
 *
 * SDM volume 2, MOVS and REP: the elements move one after the other. A copy
 * forward to a higher overlapping address therefore repeats its first elements,
 * and a copy backward shifts the block. An emulator that reads the whole block
 * first gets the forward case wrong.
 */
#include "machine/emu.h"

static test_result_t overlap(void *context)
{
    (void)context;
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    const struct emu_operand *block = &device.block;
    uint32_t common = UINT32_MAX;
    /* Repeated values pass through every DWORD, so use only bits that all of them keep. */
    for (unsigned i = 0; i < block->dwords; ++i)
        common &= block->mask[i];
    if (!common)
        TSKIP("the DWORDs of the MSI-X table keep no common bit");
    uint64_t value = (uint64_t)(common & 0x5a5a5a5a) << 32 | (common & 0xf1e2d3c5);
    unsigned last = 4 * (block->dwords - 1);
    device.regs.rsi = EMU_OPERAND;
    device.regs.rdi = EMU_AT(4);
    device.regs.rcx = block->dwords - 1;
    failures += EMU_CHECK(&device, block, value, "rep movsd");
    device.regs.rdi = EMU_AT(8);
    device.regs.rcx = block->dwords - 2;
    failures += EMU_CHECK(&device, block, value, "rep movsd");
    device.regs.rcx = block->dwords / 2 - 1;
    failures += EMU_CHECK(&device, block, value, "rep movsq");

    device.regs.flags = EMU_DF;
    device.regs.rcx = block->dwords - 1;
    device.regs.rsi = EMU_AT(last - 4);
    device.regs.rdi = EMU_AT(last);
    failures += EMU_CHECK(&device, block, value, "rep movsd");
    device.regs.flags = 0;
    device.regs.rsi = EMU_AT(4);
    device.regs.rdi = EMU_OPERAND;
    failures += EMU_CHECK(&device, block, value, "rep movsd");
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0033, overlap, "REP MOVS with overlapping device ranges keeps its order",
                      MACHINE_SDM_2, "MOVS/MOVSB/MOVSW/MOVSD/MOVSQ");
