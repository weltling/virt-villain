/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0009: STOS, INS and OUTS with a device as memory operand.
 *
 * SDM volume 2, STOS, INS and OUTS. INS and OUTS access a port and memory in
 * one instruction, so with a device as memory operand both sides leave the VM.
 * The port is CONFIG_ADDRESS at CF8h, which keeps a DWORD without effect.
 */
#include "machine/emu.h"

#define KEPT UINT64_C(0x80a5c3e4)

static unsigned port_strings(struct emu_device *device)
{
    unsigned failures = 0;
    device->regs.rdx = PCI_CONF1_ADDRESS_PORT;
    device->regs.rax = KEPT ^ 0x00111100;
    for (int backward = 0; backward < 2; ++backward) {
        device->regs.flags = backward ? EMU_DF : 0;
        device->regs.rsi = EMU_OPERAND;
        device->regs.rdi = (uintptr_t)device->scratch;
        failures += EMU_CHECK(device, &device->dword, KEPT, "outsd; in eax, dx");
        device->regs.rsi = (uintptr_t)device->scratch;
        device->regs.rdi = EMU_OPERAND;
        failures += EMU_CHECK(device, &device->dword, 0, "out dx, eax; insd");
    }
    device->regs.flags = 0;
    device->regs.rcx = device->block.dwords;
    failures += EMU_CHECK(device, &device->block, 0, "out dx, eax; rep insd");
    device->regs.rcx = 3;
    device->regs.rsi = EMU_OPERAND;
    device->regs.rdi = (uintptr_t)device->scratch;
    failures += EMU_CHECK(device, &device->block, KEPT, "rep outsd; in eax, dx");
    return failures;
}

static test_result_t string_store(void *context)
{
    (void)context;
    char error[MACHINE_ERROR_SIZE];
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    for (int backward = 0; backward < 2; ++backward) {
        int64_t last = backward ? 4 * ((int64_t)device.block.dwords - 1) : 0;
        device.regs.flags = backward ? EMU_DF : 0;
        device.regs.rdi = EMU_OPERAND;
        failures += EMU_CHECK(&device, &device.byte, 0, "stosb");
        failures += EMU_CHECK(&device, &device.byte, 0, "stosw");
        failures += EMU_CHECK(&device, &device.dword, 0, "stosd");
        failures += EMU_CHECK(&device, &device.qword, 0, "stosq");
        device.regs.rcx = device.block.dwords;
        device.regs.rdi = EMU_AT(last);
        failures += EMU_CHECK(&device, &device.block, 0, "rep stosd");
        device.regs.rcx = device.block.dwords / 2;
        device.regs.rdi = EMU_AT(last ? last - 4 : 0);
        failures += EMU_CHECK(&device, &device.block, 0, "rep stosq");
        device.regs.rcx = 0;
        failures += EMU_CHECK(&device, &device.block, 0, "rep stosq");
    }
    int ports = machine_conf1_open(error, sizeof(error));
    if (ports < 0)
        TINFRA("%s", error);
    if (ports)
        failures += port_strings(&device);
    else
        printf(RIG_TAG "-note no CONFIG_ADDRESS register, so INS and OUTS are not tested\n");
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0009, string_store, "STOS, INS and OUTS use a device as memory",
                      MACHINE_SDM_2, "STOS, INS, OUTS");
