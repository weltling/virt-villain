/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0028: Another CPU rewrites an instruction while it is emulated.
 *
 * An emulator reads the instruction again after the device access left the VM.
 * Another CPU changes the opcode and the operands in between, so the emulator
 * may see an instruction that never accessed the device. SDM volume 3, section
 * 11.1.3 leaves the result of such code open. The VM must survive and the
 * device must work afterwards.
 */
#include <pthread.h>
#include <stdatomic.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include "machine/emu.h"

#define SECONDS 5

/* Two bytes each: load, store, addition, exchange, RAM operand, invalid opcode, port, string */
static const uint8_t variants[][2] = {
    {0x8b, 0x07}, {0x89, 0x07}, {0x01, 0x07}, {0x87, 0x07}, {0x8b, 0x06}, {0x0f, 0x0b},
    {0xa5, 0x90}, {0xff, 0x37}, {0xf0, 0x8b}, {0x66, 0xa5}, {0x0f, 0xb6}, {0xc7, 0x07},
};

static atomic_int stop;

static void *rewrite(void *data)
{
    struct emu_device *device = data;
    char error[MACHINE_ERROR_SIZE];
    if (machine_pin_cpu(1, error, sizeof(error)) < 0)
        return data;
    for (unsigned i = 0; !atomic_load(&stop); ++i) {
        uint16_t value;
        memcpy(&value, variants[i % (sizeof(variants) / sizeof(variants[0]))], sizeof(value));
        *(volatile uint16_t *)device->code = value;
        for (unsigned j = 0; j < i % 61; ++j)
            atomic_signal_fence(memory_order_seq_cst);
    }
    return NULL;
}

static test_result_t code_rewrite(void *context)
{
    (void)context;
    char error[MACHINE_ERROR_SIZE];
    struct emu_device device;
    struct emu_outcome outcome;
    struct timespec now, end;
    unsigned long runs = 0, faults = 0, refused = 0;
    pthread_t writer;
    void *writer_failed;
    if (sysconf(_SC_NPROCESSORS_ONLN) < 2)
        TSKIP("the VM has only one CPU");
    EMU_OPEN(&device);
    struct emu_code code = EMU_CODE("mov eax, [rdi]; nop; nop; nop; nop; nop; nop");
    struct emu_regs regs = device.regs;
    if (machine_pin_cpu(0, error, sizeof(error)) < 0)
        TINFRA("%s", error);
    if (pthread_create(&writer, NULL, rewrite, &device))
        TINFRA("cannot start a second thread");
    clock_gettime(CLOCK_MONOTONIC, &end);
    end.tv_sec += SECONDS;
    do {
        /* The rewritten string instructions move RDI, so set the registers each time. */
        regs.rdi = (uintptr_t)device.dword.address;
        emu_run(&device, &code, 0, &regs, &outcome);
        ++runs;
        faults += outcome.exception != EMU_NONE;
        refused += outcome.exception == EMU_INVALID_OPCODE;
        clock_gettime(CLOCK_MONOTONIC, &now);
    } while (now.tv_sec < end.tv_sec);
    atomic_store(&stop, 1);
    pthread_join(writer, &writer_failed);
    if (writer_failed)
        TINFRA("cannot pin the second thread");
    printf(RIG_TAG "-note %lu runs, %lu exceptions, %lu of them invalid opcodes\n", runs, faults,
           refused);
    unsigned failures = 0;
    failures += EMU_CHECK(&device, &device.dword, 0xf1e2d3c4, "mov eax, [rdi]");
    failures += EMU_CHECK(&device, &device.qword, 0, "mov [rdi], rax");
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0028, code_rewrite, "The VM survives code that changes during emulation",
                      MACHINE_SDM_3, "11.1.3");
