/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0023: Segments with a base and a limit in 32 bit code.
 *
 * SDM volume 3, sections 3.4.4 and 6.3: outside of 64 bit mode the segment base
 * is part of the address and an access beyond the limit raises a general
 * protection fault. For MOVS from a device only the emulator sees the
 * destination, so it has to check the limit and the write permission of ES. The
 * guest creates its segments in a local descriptor table.
 */
#include <asm/ldt.h>
#include <errno.h>
#include <string.h>
#include <sys/syscall.h>
#include <unistd.h>
#include "machine/emu.h"

#define BASE 0x10000
#define VALUE UINT64_C(0xf1e2d3c4)
#define SELECTOR(entry) ((entry) << 3 | 7)

enum { SHIFTED, SHORT, READ_ONLY };

/* Return 1 when the entry is set, 0 when the kernel lacks the system call and -1 on error. */
static int set_segment(unsigned entry, uint32_t base, uint32_t limit, int in_pages, int read_only)
{
    struct user_desc segment = {
        .entry_number = entry, .base_addr = base, .limit = limit, .seg_32bit = 1,
        .limit_in_pages = in_pages != 0, .read_exec_only = read_only != 0, .useable = 1,
    };
    /* The call returns an int, which leaves the upper half of RAX undefined. */
    if ((int)syscall(SYS_modify_ldt, 0x11, &segment, sizeof(segment)) == 0)
        return 1;
    return errno == ENOSYS ? 0 : -1;
}

static test_result_t segment_limit(void *context)
{
    (void)context;
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    uint32_t scratch = (uint32_t)(uintptr_t)device.scratch;
    int status = set_segment(SHIFTED, BASE, 0xfffff, 1, 0);
    if (status > 0)
        status = set_segment(SHORT, scratch, 15, 0, 0);
    if (status > 0)
        status = set_segment(READ_ONLY, scratch, 0xfff, 0, 1);
    if (status < 0)
        TINFRA("modify_ldt: %s", strerror(errno));
    if (!status)
        TSKIP("the guest kernel lacks CONFIG_MODIFY_LDT_SYSCALL");
#define CHECK(name, segment, initial, rsi_value, rdi_value) do { \
    struct emu_case test = EMU_NARROW_CASE(&device, &device.dword, initial, name); \
    test.regs.rsi = (rsi_value); \
    test.regs.rdi = (rdi_value); \
    emu_load_segments(EMU_USER_DS, SELECTOR(segment)); \
    failures += emu_compare(&device, &test, NULL); \
} while (0)
    CHECK("mov eax, es:[edi]", SHIFTED, VALUE, 0, EMU_AT(-BASE));
    CHECK("mov es:[edi], eax", SHIFTED, 0, 0, EMU_AT(-BASE));
    CHECK("movsd", SHIFTED, 0, scratch, EMU_AT(-BASE));
    CHECK("stosd", SHIFTED, 0, 0, EMU_AT(-BASE));
    /* The last DWORD within the limit, one that crosses it and one beyond. */
    CHECK("movsd", SHORT, VALUE, EMU_OPERAND, 12);
    CHECK("movsd", SHORT, VALUE, EMU_OPERAND, 13);
    CHECK("movsd", SHORT, VALUE, EMU_OPERAND, 0x100);
    CHECK("cmpsd", SHORT, VALUE, EMU_OPERAND, 0x100);
    CHECK("cmpsd", READ_ONLY, VALUE, EMU_OPERAND, 0x100);
    CHECK("movsd", READ_ONLY, VALUE, EMU_OPERAND, 0x100);
#undef CHECK
    emu_load_segments(0, 0);
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0023, segment_limit, "Segment base and limit apply to a device access",
                      MACHINE_SDM_3, "6.3");
