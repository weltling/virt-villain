/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0014: XCHG and instructions with a LOCK prefix on a device.
 *
 * SDM volume 2: XCHG with memory swaps both operands and is always locked. LOCK
 * is valid only with a memory destination, and the result is that of the same
 * instruction without it.
 */
#include "machine/emu.h"

#define LOCKED(name, undefined) ( \
    EMU_CHECK_FLAGS(&device, byte, value, undefined, "lock " name " byte ptr [rdi], al") + \
    EMU_CHECK_FLAGS(&device, dword, value, undefined, "lock " name " dword ptr [rdi], eax") + \
    EMU_CHECK_FLAGS(&device, qword, value, undefined, "lock " name " qword ptr [rdi], rax"))

static test_result_t exchange(void *context)
{
    (void)context;
    const uint64_t value = UINT64_C(0xf1e2d3c4b5a69780);
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    const struct emu_operand *byte = &device.byte, *dword = &device.dword, *qword = &device.qword;
    failures += EMU_CHECK(&device, byte, value, "xchg [rdi], al");
    failures += EMU_CHECK(&device, byte, value, "xchg [rdi], dh");
    failures += EMU_CHECK(&device, byte, value, "xchg [rdi], ax");
    failures += EMU_CHECK(&device, dword, value, "xchg [rdi], eax");
    failures += EMU_CHECK(&device, dword, value, "xchg [rdi], r11d");
    failures += EMU_CHECK(&device, qword, value, "xchg [rdi], rax");
    failures += EMU_CHECK(&device, qword, value, "lock xchg [rdi], r12");
    failures += LOCKED("add", 0);
    failures += LOCKED("sub", 0);
    failures += LOCKED("and", EMU_AF);
    failures += LOCKED("or", EMU_AF);
    failures += LOCKED("xor", EMU_AF);
    failures += EMU_CHECK(&device, dword, value, "lock inc dword ptr [rdi]");
    failures += EMU_CHECK(&device, dword, value, "lock dec dword ptr [rdi]");
    failures += EMU_CHECK(&device, dword, value, "lock neg dword ptr [rdi]");
    failures += EMU_CHECK(&device, qword, value, "lock not qword ptr [rdi]");
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0014, exchange, "XCHG and LOCK instructions change a device",
                      MACHINE_SDM_2, "XCHG, LOCK");
