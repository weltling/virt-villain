/* SPDX-License-Identifier: Apache-2.0 */
/* MSI-X layout, table access and the device checks against a table in RAM. */
#include <assert.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "rig/msix.h"

#define ENTRIES 8

/* What the fake device does wrong */
enum fault { WORKS, SILENT, TWICE, STUCK, CORRUPTS };

struct device {
    struct rig_msix *msix;
    enum fault fault;
    uint64_t count;
};

static int device_raise(void *context)
{
    struct device *device = context;
    if (device->fault == STUCK)
        return -1;
    if (device->fault == CORRUPTS)
        rig_mmio_write32(device->msix->table + RIG_MSIX_ENTRY_SIZE + 8, 0xbad);
    if (device->fault != SILENT)
        device->count += device->fault == TWICE ? 2 : 1;
    return 0;
}

static int device_count(void *context, uint64_t *count)
{
    *count = ((struct device *)context)->count;
    return 0;
}

static void test_layout(int fd)
{
    char error[128];
    struct rig_msix_layout layout;
    /* 65 entries at 2000h of BAR 4 and a PBA at 3000h of BAR 0 */
    uint8_t config[256] = {[PCI_STATUS] = 0x10, [PCI_CAP_PTR] = 0x40, [0x40] = PCI_CAP_ID_MSI,
                           [0x41] = 0x50, [0x50] = PCI_CAP_ID_MSIX, [0x52] = 64, [0x54] = 4,
                           [0x55] = 0x20, [0x59] = 0x30};
    assert(pwrite(fd, config, sizeof(config), 0) == (ssize_t)sizeof(config));
    assert(rig_msix_layout(fd, &layout, error, sizeof(error)) == 1);
    assert(layout.capability == 0x50 && layout.entries == 65);
    assert(layout.table_bar == 4 && layout.table_offset == 0x2000);
    assert(layout.pba_bar == 0 && layout.pba_offset == 0x3000);
    assert(rig_msix_table_size(&layout) == 1040 && rig_msix_pba_size(&layout) == 16);

    /* The blocks are 2000h to 2fffh of BAR 4 and 3000h to 3fffh of BAR 0. */
    assert(rig_msix_shares_page(&layout, 4, 0x2ffc, 4));
    assert(rig_msix_shares_page(&layout, 4, 0, 0x10000));
    assert(!rig_msix_shares_page(&layout, 4, 0, 0x2000));
    assert(!rig_msix_shares_page(&layout, 4, 0x3000, 4));
    assert(!rig_msix_shares_page(&layout, 0, 0x2000, 0x1000));
    assert(rig_msix_shares_page(&layout, 0, 0x2000, 0x1001));
    assert(!rig_msix_shares_page(&layout, 0, 0x3000, 0));

    config[0x50] = 0x09;
    assert(pwrite(fd, config, sizeof(config), 0) == (ssize_t)sizeof(config));
    assert(rig_msix_layout(fd, &layout, error, sizeof(error)) == 0);
    config[0x51] = 0x40;
    assert(pwrite(fd, config, sizeof(config), 0) == (ssize_t)sizeof(config));
    assert(rig_msix_layout(fd, &layout, error, sizeof(error)) == -1);
}

typedef int check_fn(const struct rig_msix *, const struct rig_msix_source *, unsigned *, char *,
                     size_t);

static unsigned run(struct rig_msix *msix, check_fn *check, enum fault fault, int exact)
{
    char error[128];
    unsigned failures = 0;
    struct device device = {.msix = msix, .fault = fault};
    const struct rig_msix_source source = {
        .device = &device, .raise = device_raise, .count = device_count, .exact = exact,
    };
    struct msix_table_entry before[ENTRIES], actual;
    rig_msix_read_table(msix, before);
    assert(check(msix, &source, &failures, error, sizeof(error)) == 0);
    assert(rig_msix_compare(msix, before, &actual) == -1);
    return failures;
}

int main(void)
{
    char path[] = "/tmp/rig-msix-XXXXXX";
    int fd = mkstemp(path);
    assert(fd >= 0 && unlink(path) == 0);
    test_layout(fd);

    _Alignas(16) static uint8_t table[ENTRIES * RIG_MSIX_ENTRY_SIZE];
    static uint64_t pba[1];
    struct rig_msix msix = {
        .layout = {.capability = 0x50, .entries = ENTRIES}, .fd = fd,
        .table = table, .pba = (volatile uint8_t *)pba,
    };
    struct msix_table_entry entries[ENTRIES], actual;
    for (unsigned i = 0; i < ENTRIES; ++i)
        entries[i] = (struct msix_table_entry){0xfee00000u + i, i, 0x40 + i, i > 1};
    rig_msix_write_table(&msix, entries);
    assert(rig_msix_compare(&msix, entries, &actual) == -1);
    rig_mmio_write64(table + 3 * RIG_MSIX_ENTRY_SIZE, UINT64_C(0x1122334455667788));
    assert(rig_msix_compare(&msix, entries, &actual) == 3);
    assert(actual.msg_addr_lo == 0x55667788 && actual.msg_addr_hi == 0x11223344);
    rig_msix_write_table(&msix, entries);

    check_fn *const checks[] = {rig_msix_check_reprogram, rig_msix_check_concurrent};
    for (unsigned i = 0; i < 2; ++i) {
        assert(run(&msix, checks[i], WORKS, 1) == 0);
        assert(run(&msix, checks[i], SILENT, 0) == 1);
        assert(run(&msix, checks[i], TWICE, 1) == 1);
        assert(run(&msix, checks[i], TWICE, 0) == 0);
        /* It fails during the writes and again afterwards. */
        assert(run(&msix, checks[i], STUCK, 1) == 2);
    }

    /* Entry 1 has no writer in this check, so a change of it is a violation. */
    unsigned failures = 0;
    char error[128];
    struct device device = {.msix = &msix, .fault = CORRUPTS};
    const struct rig_msix_source source = {
        .device = &device, .raise = device_raise, .count = device_count,
    };
    assert(rig_msix_check_reprogram(&msix, &source, &failures, error, sizeof(error)) == 0);
    assert(failures == 1);
    close(fd);
    puts("MSI-X host checks passed");
    return 0;
}
