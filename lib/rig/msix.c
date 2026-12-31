/* SPDX-License-Identifier: Apache-2.0 */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <inttypes.h>
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include "rig/msix.h"

#ifndef RIG_TAG
#error "Define RIG_TAG when compiling lib/rig/msix.c"
#endif

#define PAGE 4096u
#define VECTOR_CONTROL 12
/* Host tests shorten these. */
#ifndef STRESS_MS
#define STRESS_MS 1000
#define DELIVERY_MS 5000
#define SETTLE_MS 200
#endif
#define STRESSED_ENTRIES 8u

#define REPORT(failures, fmt, ...) do { \
    printf(RIG_TAG "-fail %s:%d: " fmt "\n", __FILE__, __LINE__, ##__VA_ARGS__); \
    fflush(stdout); \
    ++*(failures); \
} while (0)

int rig_msix_layout(int fd, struct rig_msix_layout *layout, char *error, size_t error_size)
{
    struct pci_cap_iterator iterator = {0};
    uint8_t id;
    int position;
    while ((position = pci_cap_next(fd, &iterator, &id, error, error_size)) > 0)
        if (id == PCI_CAP_ID_MSIX)
            break;
    if (position <= 0)
        return position;
    uint16_t control;
    uint32_t table, pba;
    if (pci_cfg_read_checked(fd, position + 2, &control, sizeof(control), error,
                             error_size) < 0 ||
        pci_cfg_read_checked(fd, position + 4, &table, sizeof(table), error, error_size) < 0 ||
        pci_cfg_read_checked(fd, position + 8, &pba, sizeof(pba), error, error_size) < 0)
        return -1;
    *layout = (struct rig_msix_layout){
        .capability = (uint8_t)position, .entries = (control & RIG_MSIX_TABLE_SIZE) + 1u,
        .table_bar = table & 7, .table_offset = table & ~UINT32_C(7),
        .pba_bar = pba & 7, .pba_offset = pba & ~UINT32_C(7),
    };
    return 1;
}

uint64_t rig_msix_table_size(const struct rig_msix_layout *layout)
{
    return (uint64_t)layout->entries * RIG_MSIX_ENTRY_SIZE;
}

uint64_t rig_msix_pba_size(const struct rig_msix_layout *layout)
{
    return (layout->entries + 63u) / 64 * UINT64_C(8);
}

static int blocks_meet(uint64_t a, uint64_t a_size, uint64_t b, uint64_t b_size)
{
    return a / PAGE <= (b + b_size - 1) / PAGE && b / PAGE <= (a + a_size - 1) / PAGE;
}

int rig_msix_shares_page(const struct rig_msix_layout *layout, unsigned bar, uint64_t offset,
                         uint64_t length)
{
    if (!length)
        return 0;
    return (bar == layout->table_bar &&
            blocks_meet(offset, length, layout->table_offset, rig_msix_table_size(layout))) ||
           (bar == layout->pba_bar &&
            blocks_meet(offset, length, layout->pba_offset, rig_msix_pba_size(layout)));
}

int rig_msix_map(struct rig_msix *msix, uint64_t table, uint64_t pba, char *error,
                 size_t error_size)
{
    const uint64_t addresses[2] = {table, pba};
    const uint64_t sizes[2] = {rig_msix_table_size(&msix->layout),
                               rig_msix_pba_size(&msix->layout)};
    for (unsigned i = 0; i < 2; ++i) {
        if (rig_phys_map(&msix->mappings[i], addresses[i], (size_t)sizes[i]) < 0) {
            snprintf(error, error_size, "cannot map the MSI-X %s at 0x%" PRIx64 ": %s",
                     i ? "PBA" : "Table", addresses[i], strerror(errno));
            rig_msix_unmap(msix);
            return -1;
        }
    }
    msix->table = msix->mappings[0].base;
    msix->pba = msix->mappings[1].base;
    return 0;
}

void rig_msix_unmap(struct rig_msix *msix)
{
    for (unsigned i = 0; i < 2; ++i)
        if (msix->mappings[i].mapping)
            rig_phys_unmap(&msix->mappings[i]);
    msix->table = msix->pba = NULL;
}

int rig_msix_control(const struct rig_msix *msix, uint16_t clear, uint16_t set, char *error,
                     size_t error_size)
{
    uint16_t control;
    if (pci_cfg_read_checked(msix->fd, msix->layout.capability + 2, &control, sizeof(control),
                             error, error_size) < 0)
        return -1;
    control = (uint16_t)((control & ~clear) | set);
    return pci_cfg_write_checked(msix->fd, msix->layout.capability + 2, &control,
                                 sizeof(control), error, error_size);
}

static volatile uint8_t *entry_address(const struct rig_msix *msix, unsigned index)
{
    return msix->table + (size_t)index * RIG_MSIX_ENTRY_SIZE;
}

void rig_msix_read_entry(const struct rig_msix *msix, unsigned index,
                         struct msix_table_entry *entry)
{
    volatile uint8_t *base = entry_address(msix, index);
    entry->msg_addr_lo = rig_mmio_read32(base);
    entry->msg_addr_hi = rig_mmio_read32(base + 4);
    entry->msg_data = rig_mmio_read32(base + 8);
    entry->vector_ctrl = rig_mmio_read32(base + VECTOR_CONTROL);
}

void rig_msix_write_entry(const struct rig_msix *msix, unsigned index,
                          const struct msix_table_entry *entry)
{
    volatile uint8_t *base = entry_address(msix, index);
    rig_mmio_write32(base + VECTOR_CONTROL, entry->vector_ctrl | RIG_MSIX_MASK);
    rig_mmio_write32(base, entry->msg_addr_lo);
    rig_mmio_write32(base + 4, entry->msg_addr_hi);
    rig_mmio_write32(base + 8, entry->msg_data);
    rig_mmio_write32(base + VECTOR_CONTROL, entry->vector_ctrl);
}

void rig_msix_read_table(const struct rig_msix *msix, struct msix_table_entry *entries)
{
    for (unsigned i = 0; i < msix->layout.entries; ++i)
        rig_msix_read_entry(msix, i, &entries[i]);
}

void rig_msix_write_table(const struct rig_msix *msix, const struct msix_table_entry *entries)
{
    for (unsigned i = 0; i < msix->layout.entries; ++i)
        rig_msix_write_entry(msix, i, &entries[i]);
}

int rig_msix_compare(const struct rig_msix *msix, const struct msix_table_entry *expected,
                     struct msix_table_entry *actual)
{
    for (unsigned i = 0; i < msix->layout.entries; ++i) {
        rig_msix_read_entry(msix, i, actual);
        if (memcmp(actual, &expected[i], sizeof(*actual)))
            return (int)i;
    }
    return -1;
}

static uint64_t now_ms(void)
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (uint64_t)now.tv_sec * 1000 + (uint64_t)now.tv_nsec / 1000000;
}

/* Values that writers put into live entries. Only fixed delivery, so no NMI or INIT. */
struct messages {
    uint32_t low[4], high[4], data[4];
};

static struct messages messages(const struct msix_table_entry *entries)
{
    return (struct messages){
        .low = {entries[0].msg_addr_lo, entries[1].msg_addr_lo, 0, 0xfffffffcu},
        .high = {entries[0].msg_addr_hi, entries[1].msg_addr_hi, 0, UINT32_MAX},
        .data = {entries[0].msg_data, entries[1].msg_data, 0, entries[1].msg_data},
    };
}

enum role { ROLE_MESSAGE, ROLE_ADDRESS, ROLE_DATA, ROLE_MASK, ROLE_FUNCTION_MASK };

/* One thread. Each field has a single writer, which keeps the last value it wrote. */
struct writer {
    const struct rig_msix *msix;
    const struct messages *messages;
    const atomic_int *stop;
    enum role role;
    unsigned cpu, entries;
    struct msix_table_entry last[STRESSED_ENTRIES];
    int status;
    char error[128];
    pthread_t thread;
};

static void write_round(struct writer *writer, unsigned round)
{
    const struct messages *messages = writer->messages;
    for (unsigned i = 0; i < writer->entries; ++i) {
        volatile uint8_t *base = entry_address(writer->msix, i);
        struct msix_table_entry *last = &writer->last[i];
        unsigned pick = (round + i) % 4, other = (round / 4 + i) % 4;
        if (writer->role == ROLE_ADDRESS || writer->role == ROLE_MESSAGE) {
            last->msg_addr_lo = messages->low[pick];
            last->msg_addr_hi = messages->high[other];
            if (round & 1) {
                rig_mmio_write64(base, (uint64_t)last->msg_addr_hi << 32 | last->msg_addr_lo);
            } else {
                rig_mmio_write32(base, last->msg_addr_lo);
                rig_mmio_write32(base + 4, last->msg_addr_hi);
            }
        }
        if (writer->role == ROLE_DATA || writer->role == ROLE_MESSAGE) {
            last->msg_data = messages->data[other];
            rig_mmio_write32(base + 8, last->msg_data);
        }
        if (writer->role == ROLE_MASK) {
            last->vector_ctrl ^= RIG_MSIX_MASK;
            rig_mmio_write32(base + VECTOR_CONTROL, last->vector_ctrl);
        }
    }
    if (writer->role == ROLE_FUNCTION_MASK &&
        rig_msix_control(writer->msix, round & 1 ? 0 : RIG_MSIX_FUNCTION_MASK,
                         round & 1 ? RIG_MSIX_FUNCTION_MASK : 0, writer->error,
                         sizeof(writer->error)) < 0)
        writer->status = -1;
}

static void *write_loop(void *argument)
{
    struct writer *writer = argument;
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(writer->cpu, &set);
    /* More writers than CPUs only makes them share one. */
    sched_setaffinity(0, sizeof(set), &set);
    for (unsigned round = 0; writer->status == 0 && !atomic_load(writer->stop); ++round)
        write_round(writer, round);
    return NULL;
}

/* Wait until no interrupt arrived for SETTLE_MS. */
static int settle(const struct rig_msix_source *source, uint64_t *count)
{
    uint64_t next;
    if (source->count(source->device, count) < 0)
        return -1;
    for (uint64_t quiet = now_ms(); now_ms() - quiet < SETTLE_MS; *count = next) {
        usleep(10000);
        if (source->count(source->device, &next) < 0)
            return -1;
        if (next != *count)
            quiet = now_ms();
    }
    return 0;
}

/* One request must arrive as an interrupt on vector 0. */
static int check_delivery(const struct rig_msix_source *source, const char *after,
                          unsigned *failures, char *error, size_t error_size)
{
    uint64_t before, count = 0;
    int status = settle(source, &before);
    if (status == 0 && source->raise(source->device) < 0) {
        REPORT(failures, "the device does not complete a request after %s", after);
        return 0;
    }
    for (uint64_t start = now_ms(); status == 0; usleep(1000)) {
        status = source->count(source->device, &count);
        if (count > before || now_ms() - start >= DELIVERY_MS)
            break;
    }
    if (status == 0)
        status = settle(source, &count);
    if (status < 0) {
        snprintf(error, error_size, "cannot read the interrupt count");
        return -1;
    }
    if (count == before || (source->exact && count != before + 1))
        REPORT(failures, "vector 0 delivers %" PRIu64 " interrupts for one request after %s,"
               " expected %s1", count - before, after, source->exact ? "" : "at least ");
    return 0;
}

/* Run the writers beside a device that keeps interrupting. */
static int stress(const struct rig_msix *msix, const struct rig_msix_source *source,
                  const struct msix_table_entry *original, struct writer *writers,
                  unsigned count, const enum role *roles, unsigned entries, const char *what,
                  unsigned *failures, char *error, size_t error_size)
{
    const struct messages values = messages(original);
    long cpus = sysconf(_SC_NPROCESSORS_ONLN);
    atomic_int stop = 0;
    unsigned started = 0;
    int status = 0;
    for (; status == 0 && started < count; ++started) {
        struct writer *writer = &writers[started];
        *writer = (struct writer){
            .msix = msix, .messages = &values, .stop = &stop, .role = roles[started],
            .cpu = started % (cpus > 0 ? (unsigned)cpus : 1u), .entries = entries,
        };
        memcpy(writer->last, original, entries * sizeof(*original));
        if (pthread_create(&writer->thread, NULL, write_loop, writer)) {
            snprintf(error, error_size, "cannot start a writer thread");
            status = -1;
            break;
        }
    }
    uint64_t requests = 0;
    for (uint64_t start = now_ms(); status == 0 && now_ms() - start < STRESS_MS; ++requests)
        if (source->raise(source->device) < 0) {
            REPORT(failures, "the device does not complete a request during %s", what);
            break;
        }
    atomic_store(&stop, 1);
    for (unsigned i = 0; i < started; ++i) {
        pthread_join(writers[i].thread, NULL);
        if (status == 0 && writers[i].status < 0) {
            snprintf(error, error_size, "%s", writers[i].error);
            status = -1;
        }
    }
    if (status == 0)
        printf(RIG_TAG "-note %" PRIu64 " requests during %s\n", requests, what);
    return status;
}

static struct msix_table_entry *read_original(const struct rig_msix *msix, char *error,
                                              size_t error_size)
{
    if (msix->layout.entries < 2) {
        snprintf(error, error_size, "the check needs two MSI-X Table entries");
        return NULL;
    }
    struct msix_table_entry *entries = calloc(msix->layout.entries, sizeof(*entries));
    if (!entries)
        snprintf(error, error_size, "cannot allocate %u MSI-X Table entries",
                 msix->layout.entries);
    else
        rig_msix_read_table(msix, entries);
    return entries;
}

static void check_table(const struct rig_msix *msix, const struct msix_table_entry *expected,
                        const char *after, unsigned *failures)
{
    struct msix_table_entry actual;
    int index = rig_msix_compare(msix, expected, &actual);
    if (index >= 0)
        REPORT(failures, "entry %d reads %08" PRIx32 " %08" PRIx32 " %08" PRIx32 " %08" PRIx32
               " after %s, expected %08" PRIx32 " %08" PRIx32 " %08" PRIx32 " %08" PRIx32,
               index, actual.msg_addr_lo, actual.msg_addr_hi, actual.msg_data,
               actual.vector_ctrl, after, expected[index].msg_addr_lo,
               expected[index].msg_addr_hi, expected[index].msg_data,
               expected[index].vector_ctrl);
}

int rig_msix_check_reprogram(const struct rig_msix *msix, const struct rig_msix_source *source,
                             unsigned *failures, char *error, size_t error_size)
{
    static const enum role roles[] = {ROLE_MESSAGE};
    static const char what[] = "changes of an unmasked entry";
    struct writer writer;
    struct msix_table_entry *original = read_original(msix, error, error_size);
    if (!original)
        return -1;
    int status = stress(msix, source, original, &writer, 1, roles, 1, what, failures, error,
                        error_size);
    rig_msix_write_entry(msix, 0, &original[0]);
    check_table(msix, original, what, failures);
    if (status == 0)
        status = check_delivery(source, "the entry was programmed again while masked", failures,
                                error, error_size);
    free(original);
    return status;
}

int rig_msix_check_concurrent(const struct rig_msix *msix, const struct rig_msix_source *source,
                              unsigned *failures, char *error, size_t error_size)
{
    static const enum role roles[] = {ROLE_ADDRESS, ROLE_DATA, ROLE_MASK, ROLE_FUNCTION_MASK};
    static const char what[] = "concurrent writes";
    struct writer writers[4];
    struct msix_table_entry *original = read_original(msix, error, error_size);
    struct msix_table_entry *expected = original ? read_original(msix, error, error_size) : NULL;
    if (!expected) {
        free(original);
        return -1;
    }
    unsigned entries = msix->layout.entries < STRESSED_ENTRIES ? msix->layout.entries
                                                               : STRESSED_ENTRIES;
    int status = stress(msix, source, original, writers, 4, roles, entries, what, failures,
                        error, error_size);
    if (status == 0) {
        for (unsigned i = 0; i < entries; ++i) {
            expected[i].msg_addr_lo = writers[0].last[i].msg_addr_lo;
            expected[i].msg_addr_hi = writers[0].last[i].msg_addr_hi;
            expected[i].msg_data = writers[1].last[i].msg_data;
            expected[i].vector_ctrl = writers[2].last[i].vector_ctrl;
        }
        check_table(msix, expected, what, failures);
    }
    rig_msix_write_table(msix, original);
    if (rig_msix_control(msix, RIG_MSIX_FUNCTION_MASK, 0, error, error_size) < 0)
        status = -1;
    if (status == 0)
        status = check_delivery(source, "concurrent writes and a restored table", failures, error,
                                error_size);
    free(expected);
    free(original);
    return status;
}
