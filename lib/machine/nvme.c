/* SPDX-License-Identifier: Apache-2.0 */
#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "machine/nvme.h"
#include "rig/util.h"

#define CAP_LOW 0x00
#define CAP_HIGH 0x04
#define CC 0x14
#define CSTS 0x1c
#define AQA 0x24
#define ASQ 0x28
#define ACQ 0x30
/* 64 byte submission and 16 byte completion entries, enabled */
#define CC_VALUE (6u << 16 | 4u << 20 | 1u)
#define IDENTIFY 0x06
#define IDENTIFY_CONTROLLER 1
#define QUEUE_ENTRIES 16
#define COMMAND_MASTER 0x0004

static uint32_t reg_read(const struct machine_nvme *nvme, unsigned offset)
{
    return rig_mmio_read32((volatile uint8_t *)nvme->registers.base + offset);
}

static void reg_write(const struct machine_nvme *nvme, unsigned offset, uint32_t value)
{
    rig_mmio_write32((volatile uint8_t *)nvme->registers.base + offset, value);
}

static void reg_write_address(const struct machine_nvme *nvme, unsigned offset, void *memory)
{
    uint64_t address = rig_virt_to_phys(memory);
    reg_write(nvme, offset, (uint32_t)address);
    reg_write(nvme, offset + 4, (uint32_t)(address >> 32));
}

static int ready(const struct machine_nvme *nvme, uint32_t wanted)
{
    for (unsigned waited = 0; waited < nvme->ready_timeout_ms; ++waited) {
        if ((reg_read(nvme, CSTS) & 1) == wanted)
            return 1;
        usleep(1000);
    }
    return 0;
}

static int enable(struct machine_nvme *nvme)
{
    uint32_t cap_low = reg_read(nvme, CAP_LOW), cap_high = reg_read(nvme, CAP_HIGH);
    unsigned max_entries = (cap_low & 0xffff) + 1;
    unsigned mpsmin = (cap_high >> 16) & 0xf, mpsmax = (cap_high >> 20) & 0xf;
    unsigned timeout = (cap_low >> 24) & 0xff;

    if (max_entries < 2) {
        snprintf(nvme->error, sizeof(nvme->error),
                 "CAP.MQES supports fewer than two admin queue entries");
        return 1;
    }
    if (mpsmin > mpsmax || mpsmin != 0) {
        snprintf(nvme->error, sizeof(nvme->error),
                 "CAP.MPSMIN/MAX do not support 4 KiB pages");
        return 1;
    }
    nvme->queue_entries = max_entries < QUEUE_ENTRIES ? max_entries : QUEUE_ENTRIES;
    nvme->ready_timeout_ms = (timeout ? timeout : 1) * 500;
    nvme->stride = 4u << (cap_high & 0xf);
    nvme->next = 0;
    nvme->completion_phase = 1;
    nvme->submission = rig_alloc_pages(1);
    nvme->completion = rig_alloc_pages(1);
    nvme->data = rig_alloc_pages(1);
    reg_write(nvme, CC, 0);
    int stopped = ready(nvme, 0);
    if (stopped) {
        reg_write(nvme, AQA, (nvme->queue_entries - 1) << 16 | (nvme->queue_entries - 1));
        reg_write_address(nvme, ASQ, nvme->submission);
        reg_write_address(nvme, ACQ, nvme->completion);
        reg_write(nvme, CC, CC_VALUE);
    }
    if (!stopped || !ready(nvme, 1)) {
        snprintf(nvme->error, sizeof(nvme->error), "the NVMe controller does not become ready");
        return -1;
    }
    return 0;
}

struct machine_probe *machine_nvme_find(struct machine_probe *probes, size_t count)
{
    for (size_t i = 0; i < count; ++i)
        if (probes[i].function.class_code == MACHINE_NVME_CLASS)
            return &probes[i];
    return NULL;
}

int machine_nvme_start(struct machine_nvme *nvme, struct machine_probe *probe, unsigned vectors)
{
    struct machine_bar bar;
    char *error = nvme->error;
    size_t size = sizeof(nvme->error);
    memset(nvme, 0, sizeof(*nvme));
    nvme->probe = probe;
    nvme->irq.container = nvme->irq.group = nvme->irq.device = -1;
    for (unsigned i = 0; i < RIG_IRQ_MAX_VECTORS; ++i)
        nvme->irq.event[i] = -1;
    printf(RIG_TAG "-note using %s\n", machine_pci_name(&probe->function));
    if (vectors && rig_irq_open(&nvme->irq, probe->function.path, vectors)) {
        snprintf(error, size, "cannot observe interrupts: %.200s", nvme->irq.error);
        return -1;
    }
    if (machine_probe_msix(probe, &nvme->msix, error, size) < 0 ||
        machine_command_update(probe->fd, 0, PCI_COMMAND_MEMORY | COMMAND_MASTER, NULL, error,
                               size) < 0 ||
        machine_bar_read(probe->fd, 0, &bar, error, size) < 0)
        return -1;
    if (rig_phys_map(&nvme->registers, bar.address, 0x2000) < 0) {
        snprintf(error, size, "cannot map the controller at 0x%" PRIx64, bar.address);
        return -1;
    }
    return enable(nvme);
}

void machine_nvme_stop(struct machine_nvme *nvme)
{
    if (nvme->registers.base) {
        reg_write(nvme, CC, 0);
        rig_phys_unmap(&nvme->registers);
    }
    rig_msix_unmap(&nvme->msix);
    rig_irq_close(&nvme->irq);
}

int machine_nvme_admin(struct machine_nvme *nvme, uint8_t opcode, uint32_t cdw10, uint32_t cdw11,
                       uint32_t *result)
{
    unsigned entry = nvme->next, phase = nvme->completion_phase;
    volatile uint32_t *completion = nvme->completion + 4 * entry;
    uint32_t *command = nvme->submission + 16 * entry;
    uint64_t data = rig_virt_to_phys(nvme->data);
    memset(command, 0, 64);
    command[0] = opcode | (entry + 1) << 16;
    command[6] = (uint32_t)data;
    command[7] = (uint32_t)(data >> 32);
    command[10] = cdw10;
    command[11] = cdw11;
    nvme->next = (entry + 1) % nvme->queue_entries;
    if (!nvme->next)
        nvme->completion_phase ^= 1;
    __sync_synchronize();
    reg_write(nvme, MACHINE_NVME_DOORBELLS, nvme->next);
    for (unsigned waited = 0;
         waited < MACHINE_NVME_TIMEOUT_MS && ((completion[3] >> 16) & 1) != phase; ++waited)
        usleep(1000);
    if (((completion[3] >> 16) & 1) != phase || completion[3] >> 17)
        return 0;
    if (result)
        *result = completion[0];
    return 1;
}

int machine_nvme_identify(struct machine_nvme *nvme)
{
    return machine_nvme_admin(nvme, IDENTIFY, IDENTIFY_CONTROLLER, 0, NULL);
}

void machine_nvme_consume(const struct machine_nvme *nvme)
{
    reg_write(nvme, MACHINE_NVME_DOORBELLS + nvme->stride, nvme->next);
}

int machine_nvme_interrupts(struct machine_nvme *nvme, uint64_t wanted, unsigned timeout_ms,
                            uint64_t *count)
{
    for (unsigned waited = 0;; waited += 10) {
        if (rig_irq_read(&nvme->irq, 0, count)) {
            snprintf(nvme->error, sizeof(nvme->error), "%s", nvme->irq.error);
            return -1;
        }
        if (*count >= wanted || waited >= timeout_ms)
            return 0;
        usleep(10000);
    }
}

static int source_raise(void *device)
{
    struct machine_nvme *nvme = device;
    if (!machine_nvme_identify(nvme))
        return -1;
    machine_nvme_consume(nvme);
    return 0;
}

static int source_count(void *device, uint64_t *count)
{
    return machine_nvme_interrupts(device, 0, 0, count);
}

struct rig_msix_source machine_nvme_source(struct machine_nvme *nvme)
{
    return (struct rig_msix_source){
        .device = nvme, .raise = source_raise, .count = source_count, .exact = 1,
    };
}
