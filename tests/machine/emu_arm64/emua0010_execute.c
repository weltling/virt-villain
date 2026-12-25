/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUA0010: The VM survives code that runs from a device.
 *
 * DDI0487 section B2.10.2 leaves an instruction fetch from Device memory either
 * to a permission fault or to a fetch from the device. The code here lies in the
 * MSI-X table. It may run or raise a fault, which Linux may retry without end
 * since its page tables allow the fetch. A child process therefore runs it for a
 * limited time. The VM must not end and the device must work afterwards.
 */
#include <errno.h>
#include <signal.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <termios.h>
#include <unistd.h>
#include "machine/emu.h"

/* movz w0, #0x1234; ret */
#define DEVICE_CODE UINT64_C(0xd65f03c052824680)
#define LIMIT_MS 3000

enum { RETURNED, WRONG_VALUE, FAULTED };

static void run_child(struct emu_device *device)
{
    struct emu_outcome outcome;
    struct emu_code code = EMU_CODE("blr x1");
    struct emu_regs regs = device->regs;
    regs.x[1] = (uintptr_t)device->qword.address;
    emu_run(device, &code, 0, &regs, &outcome);
    _exit(outcome.exception != EMU_NONE ? FAULTED
          : outcome.regs.x[0] == 0x1234 ? RETURNED : WRONG_VALUE);
}

static test_result_t execute(void *context)
{
    (void)context;
    struct emu_device device;
    unsigned failures = 0;
    int status = 0;
    pid_t ended = 0;
    EMU_OPEN(&device);
    if (mprotect((void *)(uintptr_t)device.table, EMU_PAGE, PROT_READ | PROT_WRITE | PROT_EXEC) < 0)
        TSKIP("the kernel maps no executable device memory: %s", strerror(errno));
    emu_set(&device.qword, DEVICE_CODE);
    tcdrain(STDOUT_FILENO);
    pid_t child = fork();
    if (child < 0)
        TINFRA("cannot start a child process: %s", strerror(errno));
    if (!child)
        run_child(&device);
    for (unsigned waited = 0; waited < LIMIT_MS && !ended; waited += 10) {
        ended = waitpid(child, &status, WNOHANG);
        if (!ended)
            usleep(10000);
    }
    if (!ended) {
        kill(child, SIGKILL);
        waitpid(child, &status, 0);
        printf(RIG_TAG "-note the code neither returns nor raises a signal\n");
    } else if (!WIFEXITED(status)) {
        printf(RIG_TAG "-note the child ends with signal %d\n", WTERMSIG(status));
    } else if (WEXITSTATUS(status) == WRONG_VALUE) {
        MACHINE_REPORT(failures, "the code from the device returns a wrong value");
    } else {
        printf(RIG_TAG "-note the code from the device %s\n",
               WEXITSTATUS(status) == RETURNED ? "runs" : "raises a fault");
    }
    failures += EMU_CHECK(&device, &device.dword, 0xf1e2d3c4, "ldr w0, [x1]");
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUA0010, execute, "The VM survives code that runs from a device",
                      MACHINE_ARM_ARM, "B2.10.2");
