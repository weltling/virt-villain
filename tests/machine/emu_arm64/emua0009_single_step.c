/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUA0009: A debugger can step over a device access.
 *
 * DDI0487 section D2.11.3: after the stepped instruction PSTATE.SS is 0 and the
 * next instruction raises a Software Step exception. When the hypervisor
 * completes the instruction it moves the PC itself, so it has to clear
 * PSTATE.SS as well. Otherwise the step also runs the next instruction. A child
 * process runs the code under ptrace, first on RAM and then on the device.
 */
#include <elf.h>
#include <errno.h>
#include <string.h>
#include <sys/ptrace.h>
#include <sys/uio.h>
#include <sys/wait.h>
#include <unistd.h>
#include "machine/emu.h"

#define STEPS 3

struct steps {
    int64_t pc[STEPS];
    uint64_t x0;
};

/* Return 0, or -1 with errno. */
static int trace(pid_t child, uint64_t code, uint64_t address, struct steps *steps)
{
    struct {
        uint64_t x[31], sp, pc, pstate;
    } regs;
    struct iovec vector = {&regs, sizeof(regs)};
    int status;
    if (waitpid(child, &status, 0) < 0 || !WIFSTOPPED(status) ||
        ptrace(PTRACE_GETREGSET, child, (void *)NT_PRSTATUS, &vector) < 0)
        return -1;
    regs.pc = code;
    regs.x[0] = UINT64_C(0x8192a3b4c5d6e7f8);
    regs.x[1] = address;
    if (ptrace(PTRACE_SETREGSET, child, (void *)NT_PRSTATUS, &vector) < 0)
        return -1;
    for (unsigned i = 0; i < STEPS; ++i) {
        if (ptrace(PTRACE_SINGLESTEP, child, NULL, NULL) < 0 ||
            waitpid(child, &status, 0) < 0 || !WIFSTOPPED(status) ||
            ptrace(PTRACE_GETREGSET, child, (void *)NT_PRSTATUS, &vector) < 0)
            return -1;
        if (WSTOPSIG(status) != SIGTRAP) {
            errno = EFAULT;
            return -1;
        }
        steps->pc[i] = (int64_t)(regs.pc - code);
    }
    steps->x0 = regs.x[0];
    return 0;
}

static int run_steps(uint64_t code, uint64_t address, struct steps *steps)
{
    pid_t child = fork();
    if (child < 0)
        return -1;
    if (!child) {
        if (ptrace(PTRACE_TRACEME, 0, NULL, NULL) == 0)
            raise(SIGSTOP);
        _exit(1);
    }
    int result = trace(child, code, address, steps), saved = errno;
    kill(child, SIGKILL);
    waitpid(child, NULL, 0);
    errno = saved;
    return result;
}

static test_result_t single_step(void *context)
{
    (void)context;
    static const char *const names[] = {"ldr w0, [x1]", "str w0, [x1]"};
    const struct emu_code codes[] = {EMU_CODE("ldr w0, [x1]; nop; nop; nop"),
                                     EMU_CODE("str w0, [x1]; nop; nop; nop")};
    struct emu_device device;
    unsigned failures = 0;
    uint32_t start;
    EMU_OPEN(&device);
    const struct emu_operand *dword = &device.dword;
    for (unsigned i = 0; i < 2; ++i) {
        struct steps ram, actual;
        emu_start(dword, 0xf1e2d3c4, &start);
        uint64_t code = emu_place(&device, &codes[i], 0);
        if (run_steps(code, (uintptr_t)dword->mirror, &ram) < 0 ||
            run_steps(code, (uintptr_t)dword->address, &actual) < 0)
            TINFRA("%s: cannot step a child process: %s", names[i], strerror(errno));
        for (unsigned j = 0; j < STEPS; ++j)
            if (actual.pc[j] != ram.pc[j])
                MACHINE_REPORT(failures, "%s: step %u stops at byte %lld on the device and %lld in"
                               " RAM", names[i], j + 1, (long long)actual.pc[j],
                               (long long)ram.pc[j]);
        if (actual.x0 != ram.x0)
            MACHINE_REPORT(failures, "%s: X0 is 0x%016llx on the device and 0x%016llx in RAM",
                           names[i], (unsigned long long)actual.x0, (unsigned long long)ram.x0);
    }
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUA0009, single_step, "Single stepping stops after a device access",
                      MACHINE_ARM_ARM, "D2.11.3");
