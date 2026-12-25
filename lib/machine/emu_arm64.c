/* SPDX-License-Identifier: Apache-2.0 */
#define _GNU_SOURCE
#include <signal.h>
#include <string.h>
#include <ucontext.h>
#include "machine/emu.h"

const char *const emu_register_names[EMU_REGISTERS] = {
    "X0", "X1", "X2", "X3", "X4", "X5", "X6", "X7", "X8", "X9", "X10", "X11", "X12", "X13",
    "X14", "X15", "X16", "X17", "X18", "X19", "X20", "X21", "X22", "X23", "X24", "X25", "X26",
    NULL, NULL, "X29", "X30", "SP", "V0 low", "V0 high", "V1 low", "V1 high",
};

/* The assembly below uses the offsets of these fields. */
struct emu_state {
    struct emu_regs regs;
    uint64_t entry, caller_stack, leave;
};
struct emu_state emu_state __attribute__((aligned(16)));
void emu_enter(void);
extern const char emu_leave[];

/*
 * Load all registers, run the code and store all registers. X28 points to the
 * state all the time and X27 is a temporary.
 */
__asm__(
    ".pushsection .text.emu_enter,\"ax\",%progbits\n"
    ".globl emu_enter\n"
    ".globl emu_leave\n"
    ".type emu_enter, %function\n"
    "emu_enter:\n"
    "stp x19, x20, [sp, #-96]!\n stp x21, x22, [sp, #16]\n stp x23, x24, [sp, #32]\n"
    "stp x25, x26, [sp, #48]\n stp x27, x28, [sp, #64]\n stp x29, x30, [sp, #80]\n"
    "adrp x28, emu_state\n add x28, x28, :lo12:emu_state\n"
    "mov x27, sp\n str x27, [x28, #304]\n"
    "ldr x27, [x28, #288]\n msr nzcv, x27\n"
    "ldp q0, q1, [x28, #256]\n"
    "ldp x0, x1, [x28, #0]\n ldp x2, x3, [x28, #16]\n ldp x4, x5, [x28, #32]\n"
    "ldp x6, x7, [x28, #48]\n ldp x8, x9, [x28, #64]\n ldp x10, x11, [x28, #80]\n"
    "ldp x12, x13, [x28, #96]\n ldp x14, x15, [x28, #112]\n ldp x16, x17, [x28, #128]\n"
    "ldp x18, x19, [x28, #144]\n ldp x20, x21, [x28, #160]\n ldp x22, x23, [x28, #176]\n"
    "ldp x24, x25, [x28, #192]\n ldr x26, [x28, #208]\n ldp x29, x30, [x28, #232]\n"
    "ldr x27, [x28, #248]\n mov sp, x27\n"
    "ldr x27, [x28, #296]\n br x27\n"
    "emu_leave:\n"
    "stp q0, q1, [x28, #256]\n"
    "stp x0, x1, [x28, #0]\n stp x2, x3, [x28, #16]\n stp x4, x5, [x28, #32]\n"
    "stp x6, x7, [x28, #48]\n stp x8, x9, [x28, #64]\n stp x10, x11, [x28, #80]\n"
    "stp x12, x13, [x28, #96]\n stp x14, x15, [x28, #112]\n stp x16, x17, [x28, #128]\n"
    "stp x18, x19, [x28, #144]\n stp x20, x21, [x28, #160]\n stp x22, x23, [x28, #176]\n"
    "stp x24, x25, [x28, #192]\n str x26, [x28, #208]\n stp x29, x30, [x28, #232]\n"
    "mov x27, sp\n str x27, [x28, #248]\n"
    "mrs x27, nzcv\n str x27, [x28, #288]\n"
    "ldr x27, [x28, #304]\n mov sp, x27\n"
    "ldp x21, x22, [sp, #16]\n ldp x23, x24, [sp, #32]\n ldp x25, x26, [sp, #48]\n"
    "ldp x27, x28, [sp, #64]\n ldp x29, x30, [sp, #80]\n ldp x19, x20, [sp], #96\n"
    "ret\n"
    ".size emu_enter, .-emu_enter\n"
    ".popsection\n");
_Static_assert(offsetof(struct emu_state, regs.sp) == 248 &&
               offsetof(struct emu_state, regs.v) == 256 &&
               offsetof(struct emu_state, regs.flags) == 288 &&
               offsetof(struct emu_state, entry) == 296 &&
               offsetof(struct emu_state, caller_stack) == 304 &&
               offsetof(struct emu_state, leave) == 312, "layout of emu_state");

static struct {
    volatile sig_atomic_t active;
    uint64_t start;
    struct emu_outcome *outcome;
} current;

static void on_exception(int number, siginfo_t *info, void *data)
{
    ucontext_t *context = data;
    if (!current.active) {
        /* Not from the code under test. Return and take the default action. */
        signal(number, SIG_DFL);
        return;
    }
    current.outcome->exception = number;
    current.outcome->pc = (int64_t)(context->uc_mcontext.pc - current.start);
    current.outcome->address = number == SIGSEGV || number == SIGBUS ? (uintptr_t)info->si_addr : 0;
    context->uc_mcontext.pc = (uintptr_t)emu_leave;
}

int emu_catch_exceptions(void)
{
    return emu_catch(on_exception);
}

size_t emu_return_code(uint8_t *bytes)
{
    /* ldr x27, [x28, #312] and br x27 */
    static const uint32_t jump[] = {0xf9409f9b, 0xd61f0360};
    memcpy(bytes, jump, sizeof(jump));
    return sizeof(jump);
}

void emu_init_regs(const struct emu_device *device, struct emu_regs *regs)
{
    regs->x[1] = EMU_OPERAND;
    regs->sp = (uintptr_t)device->stack + EMU_PAGE - 256;
}

void emu_patch_code(const struct emu_case *test, uint8_t *bytes, uint64_t start, uint64_t operand)
{
    uint32_t instruction;
    (void)test;
    memcpy(&instruction, bytes, sizeof(instruction));
    instruction = (instruction & ~UINT32_C(0x00ffffe0)) |
                  (uint32_t)((operand - start) >> 2 & 0x7ffff) << 5;
    memcpy(bytes, &instruction, sizeof(instruction));
}

void emu_enter_code(uint64_t start, size_t size, const struct emu_regs *regs,
                    struct emu_outcome *outcome)
{
    (void)size;
    current.start = start;
    current.outcome = outcome;
    emu_state.regs = *regs;
    emu_state.entry = start;
    emu_state.leave = (uintptr_t)emu_leave;
    current.active = 1;
    __asm__ volatile("" ::: "memory");
    emu_enter();
    __asm__ volatile("" ::: "memory");
    current.active = 0;
    outcome->regs = emu_state.regs;
}

int emu_is_refusal(int exception)
{
    /* KVM reports an access without a description as an external abort. */
    return exception != EMU_NONE;
}
