/* SPDX-License-Identifier: Apache-2.0 */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <termios.h>
#include <unistd.h>
#include "machine/emu.h"
#include "rig/mmio.h"
#include "rig/pci.h"

#define ADDRESS_REACH (UINT64_C(1) << 47)
#define MAX_CODE 256
#define MAX_RETURN_CODE 32

/* Only x86_64 has 32 bit code that needs pages in the low 2 GiB. */
#ifndef MAP_32BIT
#define MAP_32BIT 0
#endif

struct emu_case emu_case(const struct emu_device *device, const char *name, struct emu_code code,
                         const struct emu_operand *operand, uint64_t initial)
{
    return (struct emu_case){.name = name, .code = code, .operand = operand, .initial = initial,
                             .regs = device->regs};
}

static uint32_t get_dword(const volatile uint8_t *address, unsigned index)
{
    return rig_mmio_read32(address + 4 * index);
}

void emu_set(const struct emu_operand *operand, uint64_t initial)
{
    for (unsigned i = 0; i < operand->dwords; ++i) {
        uint32_t value = i < 2 ? (uint32_t)(initial >> (32 * i))
                               : (uint32_t)initial ^ UINT32_C(0x9e3779b9) * i;
        if (operand->mask[i])
            rig_mmio_write32(operand->address + 4 * i, value);
    }
}

void emu_start(const struct emu_operand *operand, uint64_t initial, uint32_t *start)
{
    if (!operand)
        return;
    emu_set(operand, initial);
    for (unsigned i = 0; i < operand->dwords; ++i) {
        start[i] = get_dword(operand->address, i);
        memcpy(operand->mirror + 4 * i, &start[i], 4);
    }
}

struct emu_operand emu_header(const struct emu_device *device, unsigned offset, unsigned dwords)
{
    return (struct emu_operand){.address = device->config + offset,
                                .mirror = device->config_mirror + offset, .dwords = dwords};
}

struct emu_operand emu_measure(volatile uint8_t *page, uint8_t *mirror, unsigned offset,
                               unsigned dwords)
{
    struct emu_operand operand = {.address = page + offset, .mirror = mirror + offset,
                                  .dwords = dwords};
    for (unsigned i = 0; i < dwords; ++i) {
        rig_mmio_write32(operand.address + 4 * i, UINT32_MAX);
        uint32_t ones = get_dword(operand.address, i);
        rig_mmio_write32(operand.address + 4 * i, 0);
        operand.mask[i] = ones ^ get_dword(operand.address, i);
    }
    return operand;
}

int emu_negative_word(const struct emu_device *device)
{
    for (unsigned offset = 0; offset < 0x100; offset += 2)
        if ((get_dword(device->config, offset / 4) >> (8 * (offset % 4))) & 0x8000)
            return (int)offset;
    return -1;
}

int emu_catch(void (*handler)(int, siginfo_t *, void *))
{
    static uint8_t handler_stack[1 << 16] __attribute__((aligned(64)));
    static const int signals[] = {SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGTRAP};
    stack_t stack = {.ss_sp = handler_stack, .ss_size = sizeof(handler_stack)};
    struct sigaction action = {.sa_sigaction = handler, .sa_flags = SA_SIGINFO | SA_ONSTACK};
    /* Linux logs every fault of the init process, which would split verdict lines. */
    int fd = getpid() == 1 ? open("/proc/sys/debug/exception-trace", O_WRONLY) : -1;
    if (fd >= 0) {
        if (write(fd, "0", 1) != 1)
            printf(RIG_TAG "-note the kernel keeps logging exceptions\n");
        close(fd);
    }
    if (sigaltstack(&stack, NULL) < 0)
        return -1;
    for (size_t i = 0; i < sizeof(signals) / sizeof(signals[0]); ++i)
        if (sigaction(signals[i], &action, NULL) < 0)
            return -1;
    return 0;
}

uint64_t emu_place(struct emu_device *device, const struct emu_code *code, size_t code_offset)
{
    uint8_t leave[MAX_RETURN_CODE];
    size_t leave_size = emu_return_code(leave);
    uint8_t *start = device->code + code_offset;
    if (code_offset + code->size + leave_size > 2 * EMU_PAGE)
        return 0;
    memcpy(start, code->bytes, code->size);
    memcpy(start + code->size, leave, leave_size);
    __builtin___clear_cache((char *)start, (char *)start + code->size + leave_size);
    return (uintptr_t)start;
}

void emu_run(struct emu_device *device, const struct emu_code *code, size_t code_offset,
             const struct emu_regs *regs, struct emu_outcome *outcome)
{
    memset(outcome, 0, sizeof(*outcome));
    outcome->exception = EMU_NONE;
    uint64_t start = emu_place(device, code, code_offset);
    if (start)
        emu_enter_code(start, code->size, regs, outcome);
    else
        printf(RIG_TAG "-infra code of %zu bytes at %zu does not fit\n", code->size, code_offset);
}

static int is_address(uint64_t value, uint64_t marker)
{
    return value - marker + ADDRESS_REACH < 2 * ADDRESS_REACH;
}

static uint64_t base_of(const struct emu_operand *operand, int mirror)
{
    return !operand ? 0 : mirror ? (uintptr_t)operand->mirror : (uintptr_t)operand->address;
}

/* Run a case once and make addresses in the outcome relative to the operands again. */
static int run_once(struct emu_device *device, const struct emu_case *test, int mirror,
                    struct emu_outcome *outcome)
{
    uint8_t bytes[MAX_CODE];
    struct emu_code code = {bytes, test->code.size};
    struct emu_regs regs = test->regs;
    uint64_t *values = (uint64_t *)&regs, bases[EMU_ADDRESS_REGISTERS] = {0};
    uint64_t operand = base_of(test->operand, mirror), second = base_of(test->second, mirror);
    if (code.size > sizeof(bytes) || test->patch_offset + 8 > sizeof(bytes))
        return -1;
    memcpy(bytes, test->code.bytes, code.size);
    if (test->patch != EMU_PATCH_NONE)
        emu_patch_code(test, bytes, (uintptr_t)device->code + test->code_offset, operand);
    for (size_t i = 0; i < EMU_ADDRESS_REGISTERS; ++i) {
        if (is_address(values[i], EMU_OPERAND))
            bases[i] = operand - EMU_OPERAND;
        else if (is_address(values[i], EMU_SECOND))
            bases[i] = second - EMU_SECOND;
        values[i] += bases[i];
    }
    for (size_t i = 0; i < 2 * EMU_PAGE; ++i)
        device->scratch[i] = (uint8_t)(i * 7 + (i >> 8) + 1);
    memset(device->stack, 0, EMU_PAGE);
    if (test->prepare)
        test->prepare(device);
    emu_run(device, &code, test->code_offset, &regs, outcome);
    values = (uint64_t *)&outcome->regs;
    for (size_t i = 0; i < EMU_ADDRESS_REGISTERS; ++i)
        values[i] -= bases[i];
    if (operand && outcome->address - operand + EMU_PAGE < 2 * EMU_PAGE)
        outcome->address += EMU_OPERAND - operand;
    return 0;
}

static unsigned compare_operand(const char *name, const struct emu_operand *operand,
                                const uint32_t *start)
{
    unsigned failures = 0;
    for (unsigned i = 0; operand && i < operand->dwords; ++i) {
        uint32_t reference, actual = get_dword(operand->address, i);
        memcpy(&reference, operand->mirror + 4 * i, 4);
        uint32_t expected = (reference & operand->mask[i]) | (start[i] & ~operand->mask[i]);
        if (actual != expected)
            MACHINE_REPORT(failures, "%s: device DWORD %u holds 0x%08" PRIx32 ", expected 0x%08"
                           PRIx32, name, i, actual, expected);
    }
    return failures;
}

static unsigned compare_regs(const char *name, const struct emu_regs *actual,
                             const struct emu_regs *expected, uint64_t undefined)
{
    const uint64_t *got = (const uint64_t *)actual, *want = (const uint64_t *)expected;
    unsigned failures = 0;
    for (size_t i = 0; i < EMU_REGISTERS; ++i)
        if (emu_register_names[i] && got[i] != want[i])
            MACHINE_REPORT(failures, "%s: %s is 0x%016" PRIx64 " on the device, expected 0x%016"
                           PRIx64, name, emu_register_names[i], got[i], want[i]);
    uint64_t flags = (actual->flags ^ expected->flags) & EMU_FLAGS & ~undefined;
    if (flags)
        MACHINE_REPORT(failures, "%s: flags 0x%" PRIx64 " on the device, expected 0x%" PRIx64
                       ", differ in 0x%" PRIx64, name, actual->flags & EMU_FLAGS,
                       expected->flags & EMU_FLAGS, flags);
    return failures;
}

/* The emulator lacks the instruction. A fault keeps the state from before it. */
static unsigned compare_refused(const struct emu_case *test, const struct emu_outcome *actual,
                                const uint32_t *start)
{
    unsigned failures = 0;
    if (!test->may_refuse) {
        MACHINE_REPORT(failures, "%s: exception %d at byte %" PRId64 " on the device", test->name,
                       actual->exception, actual->pc);
        return failures;
    }
    printf(RIG_TAG "-note %s: refused with exception %d\n", test->name, actual->exception);
    if (!actual->pc)
        failures += compare_regs(test->name, &actual->regs, &test->regs, 0);
    for (unsigned i = 0; test->operand && i < test->operand->dwords; ++i)
        if (get_dword(test->operand->address, i) != start[i])
            MACHINE_REPORT(failures, "%s: the refused instruction changed device DWORD %u",
                           test->name, i);
    return failures;
}

unsigned emu_compare(struct emu_device *device, const struct emu_case *test,
                     struct emu_outcome *reference)
{
    static uint8_t memory[2 * EMU_PAGE], stack[EMU_PAGE];
    uint32_t start[EMU_MAX_DWORDS], second_start[EMU_MAX_DWORDS];
    struct emu_outcome ram, actual;
    const char *name = test->name;
    unsigned failures = 0;
    emu_start(test->operand, test->initial, start);
    emu_start(test->second, test->second_initial, second_start);
    if (run_once(device, test, 1, &ram) < 0) {
        MACHINE_REPORT(failures, "%s: the code does not fit", name);
        return failures;
    }
    memcpy(memory, device->scratch, sizeof(memory));
    memcpy(stack, device->stack, sizeof(stack));
    /* The instruction can end the VM, so let the records before it leave the UART. */
    if (test->may_refuse)
        tcdrain(STDOUT_FILENO);
    run_once(device, test, 0, &actual);
    if (reference)
        *reference = ram;
    if (actual.exception != ram.exception && emu_is_refusal(actual.exception))
        return compare_refused(test, &actual, start);
    if (actual.exception != ram.exception || actual.pc != ram.pc ||
        actual.error != ram.error || actual.address != ram.address)
        MACHINE_REPORT(failures, "%s: exception %d, error 0x%" PRIx64 ", at byte %" PRId64
                       ", address 0x%" PRIx64 " on the device, but %d, 0x%" PRIx64 ", %" PRId64
                       ", 0x%" PRIx64 " in RAM", name, actual.exception, actual.error, actual.pc,
                       actual.address, ram.exception, ram.error, ram.pc, ram.address);
    failures += compare_regs(name, &actual.regs, &ram.regs, test->undefined);
    for (size_t i = 0; i < sizeof(memory); ++i) {
        if (memory[i] == device->scratch[i])
            continue;
        MACHINE_REPORT(failures, "%s: RAM at offset %zu holds 0x%02x, expected 0x%02x", name, i,
                       device->scratch[i], memory[i]);
        break;
    }
    if (memcmp(stack, device->stack, sizeof(stack)))
        MACHINE_REPORT(failures, "%s: the stack differs", name);
    size_t traps = ram.steps < EMU_MAX_STEPS ? ram.steps : EMU_MAX_STEPS;
    if (actual.steps != ram.steps ||
        memcmp(actual.step_pc, ram.step_pc, traps * sizeof(ram.step_pc[0])))
        MACHINE_REPORT(failures, "%s: %u single step traps on the device and %u in RAM, or at"
                       " other instructions", name, actual.steps, ram.steps);
    failures += compare_operand(name, test->operand, start);
    failures += compare_operand(name, test->second, second_start);
    return failures;
}

/* Put a page of a device, or RAM, between two pages of RAM. Return the middle page. */
static uint8_t *place(uint8_t *pages, struct rig_phys_mapping *mapping)
{
    if (mprotect(pages, 3 * EMU_PAGE, PROT_READ | PROT_WRITE) < 0)
        return NULL;
    if (mapping && mremap(mapping->mapping, EMU_PAGE, EMU_PAGE, MREMAP_MAYMOVE | MREMAP_FIXED,
                          pages + EMU_PAGE) == MAP_FAILED)
        return NULL;
    return pages + EMU_PAGE;
}

static int lay_out(struct emu_device *device, struct rig_phys_mapping *config,
                   struct rig_phys_mapping *table, unsigned table_offset, unsigned entries,
                   char *error, size_t error_size)
{
    /* Page numbers. The pages between the parts stay without access. */
    enum { CODE = 0, CONFIG = 3, TABLE = 7, CONFIG_RAM = 11, TABLE_RAM = 15, SCRATCH = 19,
           GUARD = 21, STACK = 23, PAGES = 25 };
    uint8_t *pages = mmap(NULL, PAGES * EMU_PAGE, PROT_NONE,
                          MAP_PRIVATE | MAP_ANONYMOUS | MAP_32BIT, -1, 0);
    if (pages == MAP_FAILED ||
        mprotect(pages + CODE * EMU_PAGE, 2 * EMU_PAGE, PROT_READ | PROT_WRITE | PROT_EXEC) < 0 ||
        mprotect(pages + SCRATCH * EMU_PAGE, 2 * EMU_PAGE, PROT_READ | PROT_WRITE) < 0 ||
        mprotect(pages + STACK * EMU_PAGE, EMU_PAGE, PROT_READ | PROT_WRITE) < 0 ||
        !(device->config = place(pages + CONFIG * EMU_PAGE, config)) ||
        !(device->table = place(pages + TABLE * EMU_PAGE, table)) ||
        !(device->config_mirror = place(pages + CONFIG_RAM * EMU_PAGE, NULL)) ||
        !(device->table_mirror = place(pages + TABLE_RAM * EMU_PAGE, NULL)) ||
        emu_catch_exceptions() < 0) {
        snprintf(error, error_size, "cannot prepare the pages of the test: %s", strerror(errno));
        return -1;
    }
    device->code = pages + CODE * EMU_PAGE;
    device->scratch = pages + SCRATCH * EMU_PAGE;
    device->guard = pages + GUARD * EMU_PAGE;
    device->stack = pages + STACK * EMU_PAGE;
    device->byte = emu_measure(device->config, device->config_mirror, PCI_INTERRUPT_LINE, 1);
    device->block = emu_measure(device->table, device->table_mirror, table_offset,
                                entries < 2 ? 4 : 8);
    device->qword = emu_measure(device->table, device->table_mirror, table_offset, 2);
    device->dword = emu_measure(device->table, device->table_mirror, table_offset + 8, 1);
    uint64_t *regs = (uint64_t *)&device->regs;
    for (size_t i = 0; i < EMU_REGISTERS; ++i)
        regs[i] = UINT64_C(0x8192a3b4c5d6e7f8) + UINT64_C(0x0102030405060708) * i;
    device->regs.flags = 0;
    emu_init_regs(device, &device->regs);
    return 0;
}

/* Find the function without a driver that has the largest MSI-X table. */
static struct machine_probe *largest_table(struct machine_probe *probes, size_t count,
                                           unsigned *entries, char *error, size_t error_size)
{
    struct machine_probe *best = NULL;
    *entries = 0;
    for (size_t i = 0; i < count; ++i) {
        uint8_t offset;
        uint16_t control;
        if (machine_pci_capability(probes[i].fd, PCI_CAP_ID_MSIX, &offset, error,
                                   error_size) != 1 ||
            pci_cfg_read_checked(probes[i].fd, offset + 2u, &control, sizeof(control), error,
                                 error_size) < 0 || (control & 0x7ffu) + 1 <= *entries)
            continue;
        *entries = (control & 0x7ffu) + 1;
        best = &probes[i];
    }
    return best;
}

static int open_function(struct emu_device *device, struct machine_probe *probe, unsigned entries,
                         char *error, size_t error_size)
{
    uint64_t address = probe->bar.address + probe->table_offset;
    unsigned offset = address % EMU_PAGE;
    struct rig_phys_mapping config, table;
    if (machine_probe_enable(probe, error, error_size) < 0 ||
        machine_ecam_function(&probe->function, &config, error, error_size) < 0)
        return -1;
    if (rig_phys_map(&table, address - offset, EMU_PAGE) < 0) {
        snprintf(error, error_size, "cannot map 0x%" PRIx64 ": %s", address, strerror(errno));
        return -1;
    }
    device->function = probe->function;
    if (lay_out(device, &config, &table, offset, offset + 32 > EMU_PAGE ? 1 : entries, error,
                error_size) < 0)
        return -1;
    if ((device->byte.mask[0] & 0xff) != 0xff || device->dword.mask[0] != UINT32_MAX ||
        device->qword.mask[1] != UINT32_MAX) {
        snprintf(error, error_size, "%s: Interrupt Line, Message Data or Message Upper Address"
                 " does not hold every value, masks 0x%08" PRIx32 ", 0x%08" PRIx32 ", 0x%08"
                 PRIx32, machine_pci_name(&device->function), device->byte.mask[0],
                 device->dword.mask[0], device->qword.mask[1]);
        return 0;
    }
    printf(RIG_TAG "-note %s has %u MSI-X entries\n", machine_pci_name(&device->function),
           entries);
    return 1;
}

int emu_open(struct emu_device *device, char *error, size_t error_size)
{
    struct machine_probe *probes;
    size_t count;
    unsigned entries;
    memset(device, 0, sizeof(*device));
    if (sysconf(_SC_PAGESIZE) != EMU_PAGE) {
        snprintf(error, error_size, "the test needs pages of 4 KiB");
        return 0;
    }
    if (machine_probes(&probes, &count, error, error_size) < 0)
        return -1;
    struct machine_probe *probe = largest_table(probes, count, &entries, error, error_size);
    int status = 0;
    if (probe)
        status = open_function(device, probe, entries, error, error_size);
    else
        snprintf(error, error_size, "no function without a driver has an MSI-X table in memory");
    machine_probes_release(probes, count);
    /* An instruction can end the VM, so let the records before it leave the UART. */
    tcdrain(STDOUT_FILENO);
    return status;
}

int emu_open_ram(struct emu_device *device, char *error, size_t error_size)
{
    memset(device, 0, sizeof(*device));
    return lay_out(device, NULL, NULL, 0, 2, error, error_size);
}
