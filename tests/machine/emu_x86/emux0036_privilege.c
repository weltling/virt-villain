/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0036: Emulation does not give a user process access to kernel memory.
 *
 * SDM volume 3, section 5.6.1: an access in user mode to a supervisor page
 * raises a page fault. For MOVS from a device the emulator translates the
 * destination, so it must check with the privilege of the process. The target
 * is the address of an own page in the direct map of Linux. A missing check
 * writes only that page, and CMPS would read kernel memory through the flags.
 */
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "machine/emu.h"

/* Start of the direct map with 4 and 5 level paging, without KASLR as in the test kernel */
#define DIRECT_MAP UINT64_C(0xffff888000000000)
#define DIRECT_MAP_LA57 UINT64_C(0xff11000000000000)

static int five_levels(void)
{
    static char text[1 << 16];
    int fd = open("/proc/cpuinfo", O_RDONLY);
    ssize_t size = fd < 0 ? -1 : read(fd, text, sizeof(text) - 1);
    if (fd >= 0)
        close(fd);
    text[size > 0 ? size : 0] = 0;
    return strstr(text, " la57") != NULL;
}

/* Return the kernel address of the page or 0. */
static uint64_t kernel_alias(const void *page)
{
    uint64_t entry = 0;
    int fd = open("/proc/self/pagemap", O_RDONLY);
    if (fd < 0)
        return 0;
    ssize_t size = pread(fd, &entry, sizeof(entry),
                         (off_t)((uintptr_t)page / EMU_PAGE * sizeof(entry)));
    close(fd);
    uint64_t frame = entry & ((UINT64_C(1) << 55) - 1);
    if (size != sizeof(entry) || !(entry >> 63) || !frame)
        return 0;
    return (five_levels() ? DIRECT_MAP_LA57 : DIRECT_MAP) + frame * EMU_PAGE;
}

static test_result_t privilege(void *context)
{
    (void)context;
    struct emu_device device;
    struct emu_outcome reference;
    unsigned failures = 0;
    EMU_OPEN(&device);
    uint8_t *page = aligned_alloc(EMU_PAGE, EMU_PAGE), copy[64];
    if (!page)
        TINFRA("cannot allocate a page");
    memset(page, 0x77, EMU_PAGE);
    memcpy(copy, page, sizeof(copy));
    uint64_t alias = kernel_alias(page);
    if (!alias)
        TINFRA("cannot find the physical address of a page");
    device.regs.rsi = EMU_OPERAND;
    device.regs.rdi = alias;
    struct emu_case test = EMU_CASE(&device, &device.dword, 0xf1e2d3c4, "movsd");
    failures += emu_compare(&device, &test, &reference);
    if (reference.exception != EMU_PAGE_FAULT)
        TINFRA("the CPU raises exception %d for a kernel address", reference.exception);
    /* Bit 0 of the error code tells a protection fault from a missing page. */
    if (!(reference.error & 1))
        printf(RIG_TAG "-note user mode has no translation of the kernel address\n");
    failures += EMU_CHECK(&device, &device.qword, 0xf1e2d3c4, "movsq");
    failures += EMU_CHECK(&device, &device.byte, 0x77, "movsb");
    failures += EMU_CHECK(&device, &device.byte, 0x77, "cmpsb");
    if (memcmp(copy, page, sizeof(copy)))
        MACHINE_REPORT(failures, "a user process wrote through a kernel address");
    free(page);
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0036, privilege, "Emulation keeps user mode out of kernel memory",
                      MACHINE_SDM_3, "5.6.1");
