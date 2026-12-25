/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0030: CMPXCHG8B and CMPXCHG16B on a device.
 *
 * SDM volume 2: the instruction compares EDX:EAX or RDX:RAX with memory and
 * stores ECX:EBX or RCX:RBX when they are equal. Otherwise it loads memory into
 * the first pair. Only ZF changes. An emulator may refuse the 16 byte form,
 * which no device register takes as a whole.
 */
#include "machine/emu.h"
#include "rig/mmio.h"

static test_result_t wide_exchange(void *context)
{
    (void)context;
    const uint64_t value = UINT64_C(0xf1e2d3c4b5a69780);
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    for (int equal = 0; equal < 2; ++equal) {
        device.regs.rax = equal ? (uint32_t)value : 1;
        device.regs.rdx = value >> 32;
        failures += EMU_CHECK(&device, &device.qword, value, "cmpxchg8b [rdi]");
        failures += EMU_CHECK(&device, &device.qword, value, "lock cmpxchg8b [rdi]");
    }
    emu_set(&device.block, value);
    uint32_t held[4];
    for (unsigned i = 0; i < 4; ++i)
        held[i] = rig_mmio_read32(device.block.address + 4 * i);
    for (int equal = 0; equal < 2; ++equal) {
        device.regs.rax = ((uint64_t)held[1] << 32 | held[0]) ^ (equal ? 0 : 4);
        device.regs.rdx = (uint64_t)held[3] << 32 | held[2];
        failures += EMU_TRY(&device, &device.block, value, "cmpxchg16b [rdi]");
        failures += EMU_TRY(&device, &device.block, value, "lock cmpxchg16b [rdi]");
    }
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0030, wide_exchange, "CMPXCHG8B and CMPXCHG16B change a device",
                      MACHINE_SDM_2, "CMPXCHG8B/CMPXCHG16B");
