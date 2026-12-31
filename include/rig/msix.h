/* SPDX-License-Identifier: Apache-2.0 */
#ifndef RIG_MSIX_H
#define RIG_MSIX_H

#include <stddef.h>
#include <stdint.h>
#include "rig/mmio.h"
#include "rig/pci.h"

/* Message Control bits, PCIe Base 6.4 section 7.7.2.2 */
#define RIG_MSIX_ENABLE 0x8000
#define RIG_MSIX_FUNCTION_MASK 0x4000
#define RIG_MSIX_TABLE_SIZE 0x07ff
/* Mask bit of Vector Control */
#define RIG_MSIX_MASK 1u
#define RIG_MSIX_ENTRY_SIZE 16u

/* What the MSI-X Capability says, without a check of the BIR values. */
struct rig_msix_layout {
    uint8_t capability;
    unsigned entries;
    unsigned table_bar, pba_bar;
    uint64_t table_offset, pba_offset;
};

/* Return 1 when the function has MSI-X, 0 when not and -1 on error. */
int rig_msix_layout(int fd, struct rig_msix_layout *layout, char *error, size_t error_size);
/* Bytes of the table and of the PBA, which is made of QWORDs. */
uint64_t rig_msix_table_size(const struct rig_msix_layout *layout);
uint64_t rig_msix_pba_size(const struct rig_msix_layout *layout);
/* Return 1 when a range of a BAR has a naturally aligned 4 KiB block in common with them. */
int rig_msix_shares_page(const struct rig_msix_layout *layout, unsigned bar, uint64_t offset,
                         uint64_t length);

/* fd stays owned by the caller. table and pba may also come from another mapping. */
struct rig_msix {
    struct rig_msix_layout layout;
    int fd;
    volatile uint8_t *table, *pba;
    struct rig_phys_mapping mappings[2];
};

/* Map both structures through /dev/mem. layout and fd must be set. */
int rig_msix_map(struct rig_msix *msix, uint64_t table, uint64_t pba, char *error,
                 size_t error_size);
void rig_msix_unmap(struct rig_msix *msix);

/* Clear and set bits of Message Control. */
int rig_msix_control(const struct rig_msix *msix, uint16_t clear, uint16_t set, char *error,
                     size_t error_size);
void rig_msix_read_entry(const struct rig_msix *msix, unsigned index,
                         struct msix_table_entry *entry);
/* Mask the entry, fill it and write Vector Control last. */
void rig_msix_write_entry(const struct rig_msix *msix, unsigned index,
                          const struct msix_table_entry *entry);
/* Read or write every entry of the table. */
void rig_msix_read_table(const struct rig_msix *msix, struct msix_table_entry *entries);
void rig_msix_write_table(const struct rig_msix *msix, const struct msix_table_entry *entries);
/* Return the first entry that differs from expected, or -1 when all match. */
int rig_msix_compare(const struct rig_msix *msix, const struct msix_table_entry *expected,
                     struct msix_table_entry *actual);

/*
 * A device that sends a message on vector 0 per request. raise returns 0
 * once the device completed a request and -1 otherwise. count returns the
 * interrupts that arrived on vector 0 so far. exact is set when the device
 * must not send more than one message per request.
 */
struct rig_msix_source {
    void *device;
    int (*raise)(void *device);
    int (*count)(void *device, uint64_t *count);
    int exact;
};

/*
 * Checks that need a working device. The OS must have programmed entries 0
 * and 1, and vector 0 must be unmasked. They print violations with the
 * RIG_TAG prefix, count them in failures and leave the table as it was.
 * Return 0 or -1 on error.
 */

/* Change the message of the unmasked entry 0 while the device interrupts. */
int rig_msix_check_reprogram(const struct rig_msix *msix, const struct rig_msix_source *source,
                             unsigned *failures, char *error, size_t error_size);
/* Let several CPUs write addresses, data, masks and the Function Mask at the same time. */
int rig_msix_check_concurrent(const struct rig_msix *msix, const struct rig_msix_source *source,
                              unsigned *failures, char *error, size_t error_size);

#endif
