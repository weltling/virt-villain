/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0008: REP MOVS with count 0, in both directions and across pages.
 *
 * SDM volume 2, REP: the instruction repeats until RCX is 0, so a count of 0
 * accesses nothing and changes no register. DF selects the direction. The
 * RAM side also crosses a page, where an emulator that translates only the
 * first address goes wrong.
 */
#include "machine/emu.h"

static unsigned both_ways(struct emu_device *device, uint64_t ram, uint64_t flags)
{
    const struct emu_operand *block = &device->block;
    int64_t last = flags & EMU_DF ? 4 * ((int64_t)block->dwords - 1) : 0;
    unsigned failures = 0;
    device->regs.flags = flags;
    device->regs.rcx = block->dwords;
    device->regs.rsi = EMU_AT(last);
    device->regs.rdi = ram + (uint64_t)last;
    failures += EMU_CHECK(device, block, 0xf1e2d3c4b5a69780, "rep movsd");
    device->regs.rsi = ram + (uint64_t)last;
    device->regs.rdi = EMU_AT(last);
    failures += EMU_CHECK(device, block, 0, "rep movsd");
    last = last ? last - 4 : 0;
    device->regs.rcx = block->dwords / 2;
    device->regs.rsi = EMU_AT(last);
    device->regs.rdi = ram + (uint64_t)last;
    failures += EMU_CHECK(device, block, 0xf1e2d3c4b5a69780, "rep movsq");
    device->regs.rsi = ram + (uint64_t)last;
    device->regs.rdi = EMU_AT(last);
    failures += EMU_CHECK(device, block, 0, "rep movsq");
    return failures;
}

static test_result_t rep_movs(void *context)
{
    (void)context;
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    uint64_t scratch = (uintptr_t)device.scratch;
    failures += both_ways(&device, scratch + 64, 0);
    failures += both_ways(&device, scratch + 64, EMU_DF);
    /* Elements end at the page boundary, then one of them lies across it. */
    failures += both_ways(&device, scratch + EMU_PAGE - 8, 0);
    failures += both_ways(&device, scratch + EMU_PAGE - 8, EMU_DF);
    failures += both_ways(&device, scratch + EMU_PAGE - 6, 0);
    failures += both_ways(&device, scratch + EMU_PAGE - 6, EMU_DF);

    struct emu_operand header = emu_header(&device, 0, EMU_MAX_DWORDS);
    device.regs.flags = 0;
    device.regs.rsi = EMU_OPERAND;
    device.regs.rdi = scratch + EMU_PAGE - 21;
    device.regs.rcx = 64;
    failures += EMU_CHECK(&device, &header, 0, "rep movsb");
    device.regs.rcx = 32;
    failures += EMU_CHECK(&device, &header, 0, "rep movsw");

    device.regs.rcx = 0;
    failures += EMU_CHECK(&device, &header, 0, "rep movsb");
    failures += EMU_CHECK(&device, &device.block, 1, "rep movsd");
    device.regs.rdi = EMU_OPERAND;
    device.regs.rsi = scratch;
    failures += EMU_CHECK(&device, &device.block, 1, "rep movsd");
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0008, rep_movs, "REP MOVS moves blocks in both directions across pages",
                      MACHINE_SDM_2, "REP/REPE/REPZ/REPNE/REPNZ");
