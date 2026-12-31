/* SPDX-License-Identifier: Apache-2.0 */
#ifndef MACHINE_NVME_H
#define MACHINE_NVME_H

#include <stddef.h>
#include <stdint.h>
#include "machine/guest.h"
#include "machine/pci.h"
#include "rig/irq.h"
#include "rig/msix.h"

#define MACHINE_NVME_CLASS 0x010802
#define MACHINE_NVME_TIMEOUT_MS 5000
/* Offset of the first doorbell, which follows the controller registers */
#define MACHINE_NVME_DOORBELLS 0x1000

/*
 * The admin queue of an NVMe controller without a driver. Every admin
 * command completes with an interrupt on vector 0, so tests use it as a
 * device that interrupts on request.
 */
struct machine_nvme {
    struct machine_probe *probe;
    struct rig_phys_mapping registers;
    struct rig_irq irq;
    struct rig_msix msix;
    uint32_t *submission, *completion;
    void *data;
    unsigned stride, next, queue_entries, ready_timeout_ms, completion_phase;
    char error[MACHINE_ERROR_SIZE];
};

/* Return the first NVMe controller, or NULL. */
struct machine_probe *machine_nvme_find(struct machine_probe *probes, size_t count);
/*
 * Start the controller. vectors is the number of MSI-X vectors that Linux
 * shall program and count, or 0 to leave MSI-X alone. Return 0, 1 when the
 * controller lacks a needed feature and -1 on error. error tells the reason.
 * machine_nvme_stop() must follow in every case.
 */
int machine_nvme_start(struct machine_nvme *nvme, struct machine_probe *probe, unsigned vectors);
void machine_nvme_stop(struct machine_nvme *nvme);
/*
 * Run one admin command and wait for its completion. result may be NULL and
 * receives DWORD 0 of the completion. Return 1 when the command succeeded.
 */
int machine_nvme_admin(struct machine_nvme *nvme, uint8_t opcode, uint32_t cdw10, uint32_t cdw11,
                       uint32_t *result);
int machine_nvme_identify(struct machine_nvme *nvme);
/* Tell the controller that every completion was seen. */
void machine_nvme_consume(const struct machine_nvme *nvme);
/* Wait up to timeout_ms until vector 0 has seen wanted interrupts. */
int machine_nvme_interrupts(struct machine_nvme *nvme, uint64_t wanted, unsigned timeout_ms,
                            uint64_t *count);
/* A source for the checks of rig/msix.h. */
struct rig_msix_source machine_nvme_source(struct machine_nvme *nvme);

#endif
