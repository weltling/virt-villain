/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0032: An interrupted REP MOVS continues with the right element.
 *
 * SDM volume 2, REP: an exception or interrupt can stop the instruction between
 * two iterations. RSI, RDI and RCX then belong to the next element, and the
 * instruction continues when it runs again. First a missing page stops the copy
 * from a device, then timer signals hit many copies of its whole configuration
 * space.
 */
#include <errno.h>
#include <signal.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/time.h>
#include "machine/emu.h"
#include "rig/mmio.h"

#define ROUNDS 40

static volatile sig_atomic_t signals;

static void on_timer(int number)
{
    (void)number;
    ++signals;
}

static unsigned missing_page(struct emu_device *device)
{
    const struct emu_operand *block = &device->block;
    struct emu_code code = EMU_CODE("rep movsd");
    struct emu_outcome outcome;
    uint8_t *destination = device->guard - 8;
    unsigned failures = 0;
    device->regs.rcx = block->dwords;
    device->regs.rsi = EMU_OPERAND;
    device->regs.rdi = (uintptr_t)destination;
    failures += EMU_CHECK(device, block, 0xf1e2d3c4, "rep movsd");

    struct emu_regs regs = device->regs;
    regs.rsi = (uintptr_t)block->address;
    emu_run(device, &code, 0, &regs, &outcome);
    if (outcome.exception != EMU_PAGE_FAULT || outcome.regs.rcx != block->dwords - 2) {
        MACHINE_REPORT(failures, "exception %d with %llu elements left, expected a page fault with"
                       " %u", outcome.exception, (unsigned long long)outcome.regs.rcx,
                       block->dwords - 2);
        return failures;
    }
    if (mprotect(device->guard, EMU_PAGE, PROT_READ | PROT_WRITE) < 0) {
        MACHINE_REPORT(failures, "cannot provide the missing page: %s", strerror(errno));
        return failures;
    }
    regs = outcome.regs;
    emu_run(device, &code, 0, &regs, &outcome);
    for (unsigned i = 0; i < block->dwords; ++i) {
        uint32_t copied, expected = rig_mmio_read32(block->address + 4 * i);
        memcpy(&copied, destination + 4 * i, sizeof(copied));
        if (copied != expected)
            MACHINE_REPORT(failures, "DWORD %u of the continued copy is 0x%08x, expected 0x%08x",
                           i, copied, expected);
    }
    if (outcome.exception != EMU_NONE || outcome.regs.rcx)
        MACHINE_REPORT(failures, "the continued copy ends with exception %d and %llu elements left",
                       outcome.exception, (unsigned long long)outcome.regs.rcx);
    return failures;
}

static unsigned timer_signals(struct emu_device *device)
{
    struct sigaction action = {.sa_handler = on_timer, .sa_flags = SA_ONSTACK | SA_RESTART};
    struct itimerval timer = {{0, 1000}, {0, 1000}}, off = {{0, 0}, {0, 0}};
    static uint8_t expected[EMU_PAGE];
    struct emu_code code = EMU_CODE("rep movsb");
    struct emu_outcome outcome;
    unsigned failures = 0;
    for (unsigned i = 0; i < EMU_PAGE; i += 4) {
        uint32_t value = rig_mmio_read32(device->config + i);
        memcpy(expected + i, &value, sizeof(value));
    }
    sigaction(SIGALRM, &action, NULL);
    setitimer(ITIMER_REAL, &timer, NULL);
    for (unsigned i = 0; i < ROUNDS && !failures; ++i) {
        struct emu_regs regs = device->regs;
        regs.rcx = EMU_PAGE;
        regs.rsi = (uintptr_t)device->config;
        regs.rdi = (uintptr_t)device->scratch + 1;
        memset(device->scratch, 0, 2 * EMU_PAGE);
        emu_run(device, &code, 0, &regs, &outcome);
        if (outcome.exception != EMU_NONE || outcome.regs.rcx ||
            outcome.regs.rdi != regs.rdi + EMU_PAGE)
            MACHINE_REPORT(failures, "copy %u ends with exception %d and %llu bytes left", i,
                           outcome.exception, (unsigned long long)outcome.regs.rcx);
        else if (memcmp(device->scratch + 1, expected, EMU_PAGE))
            MACHINE_REPORT(failures, "copy %u differs from the configuration space", i);
    }
    setitimer(ITIMER_REAL, &off, NULL);
    printf(RIG_TAG "-note %d timer signals during %u copies\n", (int)signals, ROUNDS);
    return failures;
}

static test_result_t interrupted_copy(void *context)
{
    (void)context;
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    failures += missing_page(&device);
    failures += timer_signals(&device);
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0032, interrupted_copy, "An interrupted REP MOVS continues correctly",
                      MACHINE_SDM_2, "REP/REPE/REPZ/REPNE/REPNZ");
