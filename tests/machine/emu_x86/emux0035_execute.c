/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0035: The VM survives code that runs from a device.
 *
 * A CPU can fetch instructions from any memory address. The code here lies in
 * the MSI-X table, so each fetch leaves the VM and an emulator would have to
 * run the code. It may do so or raise an exception. The VM must not end and the
 * device must work afterwards.
 */
#include <errno.h>
#include <string.h>
#include <sys/mman.h>
#include "machine/emu.h"

/* mov eax, 0x12345678; ret; nop; nop */
#define DEVICE_CODE UINT64_C(0x9090c312345678b8)

static test_result_t execute(void *context)
{
    (void)context;
    struct emu_device device;
    struct emu_outcome outcome;
    unsigned failures = 0;
    EMU_OPEN(&device);
    if (mprotect((void *)(uintptr_t)device.table, EMU_PAGE, PROT_READ | PROT_WRITE | PROT_EXEC) < 0)
        TSKIP("the kernel maps no executable device memory: %s", strerror(errno));
    struct emu_code call = EMU_CODE("call rcx"), jump = EMU_CODE("jmp rcx");
    /* The jump leaves no return address, so its RET ends in a page fault. */
    const struct emu_code *codes[] = {&call, &jump};
    for (unsigned i = 0; i < 2; ++i) {
        struct emu_regs regs = device.regs;
        regs.rcx = (uintptr_t)device.qword.address;
        emu_set(&device.qword, DEVICE_CODE);
        printf(RIG_TAG "-note next %s\n", i ? "jmp rcx" : "call rcx");
        fflush(stdout);
        emu_run(&device, codes[i], 0, &regs, &outcome);
        printf(RIG_TAG "-note exception %d, RAX 0x%llx\n", outcome.exception,
               (unsigned long long)outcome.regs.rax);
        if (!i && outcome.exception == EMU_NONE && outcome.regs.rax != 0x12345678)
            MACHINE_REPORT(failures, "the code from the device returns 0x%llx",
                           (unsigned long long)outcome.regs.rax);
    }
    failures += EMU_CHECK(&device, &device.dword, 0xf1e2d3c4, "mov eax, [rdi]");
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0035, execute, "The VM survives code that runs from a device",
                      MACHINE_SDM_3, "5.6.1");
