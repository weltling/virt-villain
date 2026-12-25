/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0024: An access lies half in RAM and half in a device.
 *
 * SDM volume 3, section 5.7: each page of an access that crosses a page
 * boundary has its own translation. The first and the last bytes of
 * configuration space border on a page of RAM here, so an emulator has to split
 * the access and join both parts. Writes hit only the identity registers, which
 * are read only, and the end of the extended configuration space, which holds
 * no capability.
 */
#include <string.h>
#include "machine/emu.h"

/* The pages of RAM around the device and around its mirror hold the same bytes. */
static void fill_neighbors(struct emu_device *device)
{
    uint8_t *pages[] = {(uint8_t *)(uintptr_t)device->config, device->config_mirror};
    for (size_t i = 0; i < 2; ++i) {
        for (unsigned j = 0; j < 16; ++j) {
            pages[i][-1 - (int)j] = (uint8_t)(0xa1 + 3 * j);
            pages[i][EMU_PAGE + j] = (uint8_t)(0x57 + 5 * j);
        }
    }
}

#define CHECK(text) ({ \
    struct emu_case case_ = EMU_CASE(device, operand, 0, text); \
    case_.prepare = fill_neighbors; \
    emu_compare(device, &case_, NULL); \
})

/* Access half bytes on each side of the boundary at RDI + half. */
static unsigned across(struct emu_device *device, const struct emu_operand *operand, int64_t border)
{
    unsigned failures = 0;
    device->regs.rdi = EMU_AT(border - 1);
    failures += CHECK("mov ax, [rdi]");
    device->regs.rdi = EMU_AT(border - 2);
    failures += CHECK("mov eax, [rdi]");
    failures += CHECK("cmp eax, [rdi]");
    /* Read the half in RAM back. */
    failures += border ? CHECK("mov [rdi], eax; mov cx, [rdi + 2]")
                       : CHECK("mov [rdi], eax; mov cx, [rdi]");
    device->regs.rdi = EMU_AT(border - 4);
    failures += CHECK("mov rax, [rdi]");
    failures += border ? CHECK("mov [rdi], rax; mov ecx, [rdi + 4]")
                       : CHECK("mov [rdi], rax; mov ecx, [rdi]");
    device->regs.rsi = EMU_AT(border - 2);
    device->regs.rdi = (uintptr_t)device->scratch;
    failures += CHECK("movsd");
    device->regs.rsi = EMU_AT(border - 4);
    failures += CHECK("movsq");
    return failures;
}

static test_result_t split_access(void *context)
{
    (void)context;
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    struct emu_operand first = emu_header(&device, 0, 1);
    struct emu_operand last = emu_measure(device.config, device.config_mirror, EMU_PAGE - 4, 1);
    failures += across(&device, &first, 0);
    failures += across(&device, &last, 4);
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0024, split_access, "An access half in RAM and half in a device is split",
                      MACHINE_SDM_3, "5.7");
