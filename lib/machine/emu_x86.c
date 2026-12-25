/* SPDX-License-Identifier: Apache-2.0 */
#define _GNU_SOURCE
#include <signal.h>
#include <string.h>
#include <ucontext.h>
#include "machine/emu.h"

#define FLAGS_BASE 0x202
#define TRAP_FLAG 0x100
#define USER_CS 0x33

const char *const emu_register_names[EMU_REGISTERS] = {
    "RAX", "RBX", "RCX", "RDX", "RSI", "RDI", "RBP", "RSP",
    "R8", "R9", "R10", "R11", "R12", "R13", "R14", "R15",
};

/* The assembly below uses the offsets of these fields. */
struct emu_state {
    struct emu_regs regs;
    uint64_t entry, caller_stack;
};
struct emu_state emu_state;
void emu_enter(void);
extern const char emu_leave[];

/* Load all registers, run the code and store all registers. No register is free. */
__asm__(
    ".pushsection .text.emu_enter,\"ax\",@progbits\n"
    ".globl emu_enter\n"
    ".globl emu_leave\n"
    ".type emu_enter, @function\n"
    "emu_enter:\n"
    "push %rbx\n push %rbp\n push %r12\n push %r13\n push %r14\n push %r15\n"
    "mov %rsp, emu_state+144(%rip)\n"
    "pushq emu_state+128(%rip)\n"
    "popfq\n"
    "mov emu_state+0(%rip), %rax\n mov emu_state+8(%rip), %rbx\n"
    "mov emu_state+16(%rip), %rcx\n mov emu_state+24(%rip), %rdx\n"
    "mov emu_state+32(%rip), %rsi\n mov emu_state+40(%rip), %rdi\n"
    "mov emu_state+48(%rip), %rbp\n mov emu_state+56(%rip), %rsp\n"
    "mov emu_state+64(%rip), %r8\n mov emu_state+72(%rip), %r9\n"
    "mov emu_state+80(%rip), %r10\n mov emu_state+88(%rip), %r11\n"
    "mov emu_state+96(%rip), %r12\n mov emu_state+104(%rip), %r13\n"
    "mov emu_state+112(%rip), %r14\n mov emu_state+120(%rip), %r15\n"
    "jmp *emu_state+136(%rip)\n"
    "emu_leave:\n"
    "mov %rax, emu_state+0(%rip)\n mov %rbx, emu_state+8(%rip)\n"
    "mov %rcx, emu_state+16(%rip)\n mov %rdx, emu_state+24(%rip)\n"
    "mov %rsi, emu_state+32(%rip)\n mov %rdi, emu_state+40(%rip)\n"
    "mov %rbp, emu_state+48(%rip)\n mov %rsp, emu_state+56(%rip)\n"
    "mov %r8, emu_state+64(%rip)\n mov %r9, emu_state+72(%rip)\n"
    "mov %r10, emu_state+80(%rip)\n mov %r11, emu_state+88(%rip)\n"
    "mov %r12, emu_state+96(%rip)\n mov %r13, emu_state+104(%rip)\n"
    "mov %r14, emu_state+112(%rip)\n mov %r15, emu_state+120(%rip)\n"
    "mov emu_state+144(%rip), %rsp\n"
    "pushfq\n"
    "popq emu_state+128(%rip)\n"
    "cld\n"
    "pop %r15\n pop %r14\n pop %r13\n pop %r12\n pop %rbp\n pop %rbx\n"
    "ret\n"
    ".size emu_enter, .-emu_enter\n"
    ".popsection\n");
_Static_assert(offsetof(struct emu_state, regs.flags) == 128 &&
               offsetof(struct emu_state, entry) == 136 &&
               offsetof(struct emu_state, caller_stack) == 144, "layout of emu_state");

static struct {
    volatile sig_atomic_t active;
    uintptr_t start, end;
    struct emu_outcome *outcome;
} current;

static void on_exception(int number, siginfo_t *info, void *data)
{
    ucontext_t *context = data;
    greg_t *regs = context->uc_mcontext.gregs;
    struct emu_outcome *outcome = current.outcome;
    if (!current.active) {
        /* Not from the code under test. Return and take the default action. */
        signal(number, SIG_DFL);
        return;
    }
    int64_t pc = (int64_t)((uintptr_t)regs[REG_RIP] - current.start);
    if (number == SIGTRAP) {
        if (outcome->steps < EMU_MAX_STEPS)
            outcome->step_pc[outcome->steps] = pc;
        ++outcome->steps;
        if ((uintptr_t)regs[REG_RIP] >= current.end || outcome->steps > 4 * EMU_MAX_STEPS)
            regs[REG_EFL] &= ~(greg_t)TRAP_FLAG;
        return;
    }
    outcome->exception = (int)regs[REG_TRAPNO];
    outcome->error = (uint64_t)regs[REG_ERR];
    outcome->address = outcome->exception == EMU_PAGE_FAULT ? (uintptr_t)info->si_addr : 0;
    outcome->pc = pc;
    regs[REG_RIP] = (greg_t)(uintptr_t)emu_leave;
    regs[REG_CSGSFS] = (regs[REG_CSGSFS] & ~(greg_t)0xffff) | USER_CS;
    regs[REG_EFL] &= ~(greg_t)TRAP_FLAG;
}

int emu_catch_exceptions(void)
{
    return emu_catch(on_exception);
}

size_t emu_return_code(uint8_t *bytes)
{
    static const uint8_t jump[] = {0xff, 0x25, 0, 0, 0, 0}; /* jmp [rip] */
    uint64_t back = (uintptr_t)emu_leave;
    memcpy(bytes, jump, sizeof(jump));
    memcpy(bytes + sizeof(jump), &back, sizeof(back));
    return sizeof(jump) + sizeof(back);
}

void emu_init_regs(const struct emu_device *device, struct emu_regs *regs)
{
    regs->rsi = (uintptr_t)device->scratch;
    regs->rdi = EMU_OPERAND;
    regs->rsp = (uintptr_t)device->stack + EMU_PAGE - 256;
}

void emu_patch_code(const struct emu_case *test, uint8_t *bytes, uint64_t start, uint64_t operand)
{
    uint64_t value = test->patch == EMU_PATCH_REL32 ? operand - start - test->code.size : operand;
    memcpy(bytes + test->patch_offset, &value, test->patch == EMU_PATCH_ABS64 ? 8 : 4);
}

void emu_enter_code(uint64_t start, size_t size, const struct emu_regs *regs,
                    struct emu_outcome *outcome)
{
    current.start = start;
    current.end = start + size;
    current.outcome = outcome;
    emu_state.regs = *regs;
    emu_state.regs.flags |= FLAGS_BASE;
    emu_state.entry = start;
    current.active = 1;
    __asm__ volatile("" ::: "memory");
    emu_enter();
    __asm__ volatile("" ::: "memory");
    current.active = 0;
    outcome->regs = emu_state.regs;
}

int emu_is_refusal(int exception)
{
    return exception == EMU_INVALID_OPCODE;
}

void emu_load_segments(unsigned ds, unsigned es)
{
    __asm__ volatile("mov %0, %%ds\n\tmov %1, %%es" : : "r"(ds), "r"(es));
}

struct emu_case emu_narrow_case(const struct emu_device *device, const char *name,
                                struct emu_code code, const struct emu_operand *operand,
                                uint64_t initial)
{
    static const uint8_t marker[] = {0x44, 0x33, 0x22, 0x11};
    struct emu_case test = emu_case(device, name, code, operand, initial);
    uint64_t *regs = (uint64_t *)&test.regs;
    /* The upper halves of the registers are undefined after a change of mode. */
    for (size_t i = 0; i < EMU_REGISTERS; ++i)
        if (regs[i] >> 56 != EMU_OPERAND >> 56)
            regs[i] = (uint32_t)regs[i];
    test.regs.rbx = (uintptr_t)device->code;
    for (size_t i = 0; i + sizeof(marker) <= code.size; ++i) {
        if (memcmp(code.bytes + i, marker, sizeof(marker)))
            continue;
        test.patch = EMU_PATCH_ABS32;
        test.patch_offset = i;
        break;
    }
    return test;
}
