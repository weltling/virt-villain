/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0010: LODS, SCAS and CMPS read a device and stop at the right element.
 *
 * SDM volume 2: REPE and REPNE end SCAS and CMPS when RCX is 0 or when ZF no
 * longer matches. The flags come from the last comparison, and RSI, RDI and RCX
 * show how far the instruction got.
 */
#include <string.h>
#include "machine/emu.h"

#define PATTERN UINT64_C(0xf1e2d3c4b5a69780)

static unsigned differing; /* DWORD that differs between RAM and the device */

static void copy_block(struct emu_device *device)
{
    memcpy(device->scratch, device->block.mirror, 4 * device->block.dwords);
    if (differing < device->block.dwords)
        device->scratch[4 * differing] ^= 0x10;
}

static unsigned single(struct emu_device *device)
{
    static const uint64_t values[] = {0, PATTERN, PATTERN >> 32, UINT64_MAX};
    unsigned failures = 0;
    for (int backward = 0; backward < 2; ++backward) {
        device->regs.flags = backward ? EMU_DF : 0;
        device->regs.rsi = EMU_OPERAND;
        device->regs.rdi = (uintptr_t)device->scratch + 64;
        failures += EMU_CHECK(device, &device->byte, 0xa5, "lodsb");
        failures += EMU_CHECK(device, &device->byte, 0xa5, "lodsw");
        failures += EMU_CHECK(device, &device->dword, PATTERN, "lodsd");
        failures += EMU_CHECK(device, &device->qword, PATTERN, "lodsq");
        failures += EMU_CHECK(device, &device->byte, 0xa5, "cmpsb");
        failures += EMU_CHECK(device, &device->dword, PATTERN, "cmpsd");
        failures += EMU_CHECK(device, &device->qword, PATTERN, "cmpsq");
        device->regs.rdi = EMU_OPERAND;
        for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); ++i) {
            device->regs.rax = values[i];
            failures += EMU_CHECK(device, &device->byte, PATTERN, "scasb");
            failures += EMU_CHECK(device, &device->byte, PATTERN, "scasw");
            failures += EMU_CHECK(device, &device->dword, PATTERN, "scasd");
            failures += EMU_CHECK(device, &device->qword, PATTERN, "scasq");
        }
    }
    return failures;
}

#define CHECK_COPY(text) ({ \
    struct emu_case case_ = EMU_CASE(device, &device->block, PATTERN, text); \
    case_.prepare = copy_block; \
    emu_compare(device, &case_, NULL); \
})

static unsigned repeated(struct emu_device *device)
{
    const struct emu_operand *block = &device->block;
    unsigned failures = 0;
    device->regs.flags = 0;
    device->regs.rcx = block->dwords;
    /* Message Data of the first entry holds this value, so the scan ends there. */
    device->regs.rax = (uint32_t)PATTERN ^ UINT32_C(0x9e3779b9) * 2;
    device->regs.rdi = EMU_OPERAND;
    failures += EMU_CHECK(device, block, PATTERN, "repne scasd");
    failures += EMU_CHECK(device, block, PATTERN, "repe scasd");
    device->regs.rax = 0x01020304;
    failures += EMU_CHECK(device, block, PATTERN, "repne scasd");
    for (differing = 0; differing <= block->dwords; ++differing) {
        device->regs.rsi = EMU_OPERAND;
        device->regs.rdi = (uintptr_t)device->scratch;
        failures += CHECK_COPY("repe cmpsd");
        failures += CHECK_COPY("repne cmpsd");
        device->regs.rsi = (uintptr_t)device->scratch;
        device->regs.rdi = EMU_OPERAND;
        failures += CHECK_COPY("repe cmpsd");
    }
    device->regs.rcx = 0;
    failures += CHECK_COPY("repe cmpsd");
    device->regs.rcx = block->dwords;
    return failures;
}

static test_result_t string_compare(void *context)
{
    (void)context;
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    failures += single(&device);
    failures += repeated(&device);
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0010, string_compare, "LODS, SCAS and CMPS read a device",
                      MACHINE_SDM_2, "LODS, SCAS, CMPS");
