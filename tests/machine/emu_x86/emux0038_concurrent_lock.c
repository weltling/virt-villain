/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0038: Two CPUs change one device register with LOCK instructions.
 *
 * SDM volume 3, section 11.1.2.2: a LOCK instruction is atomic for other CPUs.
 * An emulator completes it with a separate read and write of the device, so
 * additions of both CPUs can get lost. No device protocol depends on this, so
 * lost additions are only a note. The VM must survive the race, the register
 * must hold a value that the additions can produce and it must work afterwards.
 */
#include <inttypes.h>
#include <pthread.h>
#include <stdatomic.h>
#include <unistd.h>
#include "machine/emu.h"
#include "rig/mmio.h"

#define ADDITIONS 5000

static atomic_int ready;

struct worker {
    volatile uint8_t *address;
    unsigned cpu;
};

static void *add(void *data)
{
    struct worker *worker = data;
    char error[MACHINE_ERROR_SIZE];
    if (machine_pin_cpu(worker->cpu, error, sizeof(error)) < 0)
        return data;
    atomic_fetch_add(&ready, 1);
    while (atomic_load(&ready) < 2)
        ;
    for (unsigned i = 0; i < ADDITIONS; ++i)
        __atomic_fetch_add((volatile uint32_t *)worker->address, 1, __ATOMIC_SEQ_CST);
    return NULL;
}

static test_result_t concurrent_lock(void *context)
{
    (void)context;
    struct emu_device device;
    unsigned failures = 0;
    pthread_t threads[2];
    void *failed[2];
    if (sysconf(_SC_NPROCESSORS_ONLN) < 2)
        TSKIP("the VM has only one CPU");
    EMU_OPEN(&device);
    /* Without this check a missing LOCK handler would end the init process. */
    failures += EMU_CHECK(&device, &device.dword, 7, "lock add dword ptr [rdi], 1");
    if (failures)
        return TEST_FAIL;
    struct worker workers[] = {{device.dword.address, 0}, {device.dword.address, 1}};
    emu_set(&device.dword, 0);
    for (unsigned i = 0; i < 2; ++i)
        if (pthread_create(&threads[i], NULL, add, &workers[i]))
            TINFRA("cannot start a thread");
    for (unsigned i = 0; i < 2; ++i)
        pthread_join(threads[i], &failed[i]);
    if (failed[0] || failed[1])
        TINFRA("cannot pin a thread");
    uint32_t sum = rig_mmio_read32(device.dword.address);
    printf(RIG_TAG "-note %" PRIu32 " of %u additions are left\n", sum, 2 * ADDITIONS);
    /* The last addition of either CPU follows at least one more of its own. */
    if (sum < 2 || sum > 2 * ADDITIONS)
        MACHINE_REPORT(failures, "the register holds %" PRIu32 " after %u additions", sum,
                       2 * ADDITIONS);
    failures += EMU_CHECK(&device, &device.dword, 0xf1e2d3c4, "mov eax, [rdi]");
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0038, concurrent_lock, "Two CPUs race with LOCK on a device register",
                      MACHINE_SDM_3, "11.1.2.2");
