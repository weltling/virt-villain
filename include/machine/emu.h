/* SPDX-License-Identifier: Apache-2.0 */
#ifndef MACHINE_EMU_H
#define MACHINE_EMU_H

/*
 * An instruction that accesses a device leaves the VM and is completed by an
 * emulator, which belongs to the hypervisor or to the VMM. Every check runs the
 * same instruction bytes on RAM and on a device register. The CPU executes the
 * first run itself, so it is the reference for the registers, flags, memory and
 * faults of the second run.
 *
 * The device is a PCI function without a driver. Its MSI-X table takes aligned
 * DWORD and QWORD accesses and is inert while MSI-X is disabled. Its
 * configuration space takes bytes, words and DWORDs through ECAM, and Interrupt
 * Line is a byte without effect.
 *
 * lib/machine/emu.c holds everything that does not depend on the instruction
 * set. An architecture adds a header with struct emu_regs and EMU_CODE and a
 * source with the functions listed under "Per architecture" below.
 */
#include <signal.h>
#include <stddef.h>
#include <stdint.h>
#include "machine/guest.h"
#include "machine/pci.h"

struct emu_code {
    const uint8_t *bytes;
    size_t size;
};

#if defined(__x86_64__)
#include "machine/emu_x86.h"
#elif defined(__aarch64__)
#include "machine/emu_arm64.h"
#else
#error "no instruction emulation tests for this architecture"
#endif

#define EMU_PAGE 4096
#define EMU_MAX_DWORDS 16
#define EMU_MAX_STEPS 16
#define EMU_NONE (-1) /* No exception */

/*
 * A register with one of these values gets the address of an operand of the
 * case, which differs between both runs. The offset may be negative.
 */
#define EMU_OPERAND UINT64_C(0x0e00000000000000)
#define EMU_SECOND UINT64_C(0x0d00000000000000)
#define EMU_AT(offset) (EMU_OPERAND + (uint64_t)(int64_t)(offset))
#define EMU_SECOND_AT(offset) (EMU_SECOND + (uint64_t)(int64_t)(offset))

/* Consecutive DWORDs of a device and the bits that a write changes in each */
struct emu_operand {
    volatile uint8_t *address;
    uint8_t *mirror; /* RAM that stands for address in the reference run */
    unsigned dwords;
    uint32_t mask[EMU_MAX_DWORDS];
};

/* On x86_64 all pages lie in the low 2 GiB, within reach of 32 bit code. */
struct emu_device {
    struct machine_function function;
    struct emu_operand byte;  /* Interrupt Line, for bytes and words */
    struct emu_operand dword; /* Message Data */
    struct emu_operand qword; /* Message Address */
    struct emu_operand block; /* One or two whole table entries */
    volatile uint8_t *config; /* Configuration space between two pages of RAM */
    uint8_t *config_mirror;
    volatile uint8_t *table;  /* The page with the table between two pages of RAM */
    uint8_t *table_mirror;
    uint8_t *code;            /* Two pages */
    uint8_t *scratch;         /* Two pages, filled with a pattern before each run */
    uint8_t *guard;           /* Follows scratch and faults on every access */
    uint8_t *stack;           /* One page for the stack of the code */
    struct emu_regs regs;     /* Initial registers of EMU_CASE */
};

struct emu_case {
    const char *name;
    struct emu_code code;
    const struct emu_operand *operand, *second;
    uint64_t initial, second_initial; /* The first two DWORDs. Others get a pattern */
    struct emu_regs regs;
    uint64_t undefined;               /* Flags that the instruction leaves undefined */
    size_t code_offset;               /* Position within the two code pages */
    enum emu_patch patch;             /* Puts the operand address into the code */
    size_t patch_offset;
    int may_refuse;                   /* Accept a fault without effects on the device */
    void (*prepare)(struct emu_device *device);
};

struct emu_outcome {
    struct emu_regs regs;
    int exception;    /* EMU_NONE, a vector on x86_64 or a signal on ARM64 */
    uint64_t error;   /* Error code of the exception on x86_64 */
    int64_t pc;       /* Of the exception, relative to the code */
    uint64_t address; /* Of a page fault */
    unsigned steps;   /* Single step traps */
    int64_t step_pc[EMU_MAX_STEPS];
};

/* Return 1 when a device is ready, 0 when the VM offers none and -1 on error. */
int emu_open(struct emu_device *device, char *error, size_t error_size);
/* The same pages with RAM as the device, for checks on the host. Return 0 or -1. */
int emu_open_ram(struct emu_device *device, char *error, size_t error_size);
/* DWORDs of the configuration header that a case only reads. */
struct emu_operand emu_header(const struct emu_device *device, unsigned offset, unsigned dwords);
/* DWORDs at offset of a page. Writing ones and zeros shows which bits a write changes. */
struct emu_operand emu_measure(volatile uint8_t *page, uint8_t *mirror, unsigned offset,
                               unsigned dwords);
/*
 * Find a word of the first 256 bytes of configuration space with bit 15 set.
 * Return its offset or -1.
 */
int emu_negative_word(const struct emu_device *device);
/* Write initial and a pattern to the operand. */
void emu_set(const struct emu_operand *operand, uint64_t initial);
/* Set the operand and copy what it then holds to start and to the mirror. */
void emu_start(const struct emu_operand *operand, uint64_t initial, uint32_t *start);
/* Run a case on RAM and on the device and report each difference. Return their number. */
unsigned emu_compare(struct emu_device *device, const struct emu_case *test,
                     struct emu_outcome *reference);
/* Copy code and a return to the code pages. Return its address, or 0 when it does not fit. */
uint64_t emu_place(struct emu_device *device, const struct emu_code *code, size_t code_offset);
/* Run code with regs and store the outcome. */
void emu_run(struct emu_device *device, const struct emu_code *code, size_t code_offset,
             const struct emu_regs *regs, struct emu_outcome *outcome);

/*
 * Per architecture. struct emu_regs consists of 64 bit values. The first
 * EMU_ADDRESS_REGISTERS of them may hold addresses and the last one holds the
 * flags, of which EMU_FLAGS are compared.
 */
#define EMU_REGISTERS (sizeof(struct emu_regs) / sizeof(uint64_t) - 1)
/* EMU_REGISTERS names. A register without a name belongs to the helper. */
extern const char *const emu_register_names[];
/* Instructions that jump from the end of the code back to the helper */
size_t emu_return_code(uint8_t *bytes);
/* Set the operand and stack registers, on top of a pattern in all others. */
void emu_init_regs(const struct emu_device *device, struct emu_regs *regs);
/* Put the address of the operand into a copy of the code that runs at start. */
void emu_patch_code(const struct emu_case *test, uint8_t *bytes, uint64_t start,
                    uint64_t operand);
/* Load regs, continue at start and store the registers and an exception to outcome. */
void emu_enter_code(uint64_t start, size_t size, const struct emu_regs *regs,
                    struct emu_outcome *outcome);
/* Return 1 when exception on the device means that the emulator lacks the instruction. */
int emu_is_refusal(int exception);
/* Call emu_catch with the handler of the architecture. */
int emu_catch_exceptions(void);
/* Handle the signals of all CPU exceptions on a separate stack. */
int emu_catch(void (*handler)(int, siginfo_t *, void *));

struct emu_case emu_case(const struct emu_device *device, const char *name, struct emu_code code,
                         const struct emu_operand *operand, uint64_t initial);
#define EMU_CASE(device, operand, initial, text) \
    emu_case(device, text, EMU_CODE(text), operand, initial)
#define EMU_CHECK_FLAGS(device, operand, initial, undefined_flags, text) ({ \
    struct emu_case emu_case_ = EMU_CASE(device, operand, initial, text); \
    emu_case_.undefined = (undefined_flags); \
    emu_compare(device, &emu_case_, NULL); \
})
#define EMU_CHECK(device, operand, initial, text) \
    EMU_CHECK_FLAGS(device, operand, initial, 0, text)
/* The same for rare instructions, which an emulator may refuse without effects. */
#define EMU_TRY_FLAGS(device, operand, initial, undefined_flags, text) ({ \
    struct emu_case emu_case_ = EMU_CASE(device, operand, initial, text); \
    emu_case_.undefined = (undefined_flags); \
    emu_case_.may_refuse = 1; \
    emu_compare(device, &emu_case_, NULL); \
})
#define EMU_TRY(device, operand, initial, text) \
    EMU_TRY_FLAGS(device, operand, initial, 0, text)

/* Open the device in a test and leave the test when that fails. */
#define EMU_OPEN(device) do { \
    char emu_error_[MACHINE_ERROR_SIZE]; \
    int emu_status_ = emu_open(device, emu_error_, sizeof(emu_error_)); \
    if (emu_status_ < 0) \
        TINFRA("%s", emu_error_); \
    if (!emu_status_) \
        TSKIP("%s", emu_error_); \
} while (0)

#if defined(__x86_64__)
/*
 * Run text in the 32 bit user code segment between two far jumps. RBX holds the
 * start of the code. The 32 bit part starts at byte 64 and the 64 bit part
 * continues at byte 128. The address 11223344h stands for that of the operand.
 */
struct emu_case emu_narrow_case(const struct emu_device *device, const char *name,
                                struct emu_code code, const struct emu_operand *operand,
                                uint64_t initial);
#define EMU_NARROW_CASE(device, operand, initial, text) \
    emu_narrow_case(device, text, EMU_NARROW_CODE(text), operand, initial)
#endif

#endif
