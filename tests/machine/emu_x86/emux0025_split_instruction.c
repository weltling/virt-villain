/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0025: An instruction that accesses a device lies across two pages.
 *
 * SDM volume 3, section 5.7: an instruction may cross a page boundary. An
 * emulator that fetches the bytes itself has to translate both pages. When the
 * second page is missing, the fetch faults at its start and the device sees no
 * access.
 */
#include <string.h>
#include <sys/mman.h>
#include "machine/emu.h"

static struct emu_code partial;
static size_t present;

/* Put the first bytes of the instruction right below the guard page. */
static void place_before_guard(struct emu_device *device)
{
    memcpy(device->guard - present, partial.bytes, present);
}

static test_result_t split_instruction(void *context)
{
    (void)context;
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    device.regs.rdi = EMU_AT(-0x12345678);
    struct emu_case tests[] = {
        EMU_CASE(&device, &device.dword, 0xf1e2d3c4, "mov eax, [rdi + 0x12345678]"),
        EMU_CASE(&device, &device.qword, 0, "mov qword ptr [rdi + 0x12345678], -0x1234"),
        EMU_CASE(&device, &device.dword, 0, "add dword ptr [rdi + 0x12345678], 0x11223344"),
    };
    for (size_t i = 0; i < sizeof(tests) / sizeof(tests[0]); ++i) {
        for (size_t split = 1; split < tests[i].code.size; ++split) {
            tests[i].code_offset = EMU_PAGE - split;
            failures += emu_compare(&device, &tests[i], NULL);
        }
    }
    if (mprotect(device.guard - EMU_PAGE, EMU_PAGE, PROT_READ | PROT_WRITE | PROT_EXEC) < 0)
        TINFRA("cannot make the page before the guard page executable");
    for (size_t i = 0; i < sizeof(tests) / sizeof(tests[0]); ++i) {
        partial = tests[i].code;
        for (present = 1; present < partial.size; ++present) {
            struct emu_outcome outcome;
            struct emu_case test = EMU_CASE(&device, tests[i].operand, 0, "jmp rax");
            test.regs.rax = (uintptr_t)device.guard - present;
            test.prepare = place_before_guard;
            failures += emu_compare(&device, &test, &outcome);
            if (outcome.exception != EMU_PAGE_FAULT)
                TINFRA("the CPU raises exception %d for a missing page", outcome.exception);
        }
    }
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0025, split_instruction, "An instruction across two pages uses a device",
                      MACHINE_SDM_3, "5.7");
