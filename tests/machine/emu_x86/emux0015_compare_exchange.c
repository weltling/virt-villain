/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUX0015: CMPXCHG and XADD on a device.
 *
 * SDM volume 2: CMPXCHG compares the accumulator with memory. When they are
 * equal it sets ZF and stores the source, and otherwise it loads memory into
 * the accumulator. XADD stores the sum and returns the old value.
 */
#include "machine/emu.h"

#define PAIR(operand, prefix) ( \
    EMU_CHECK(&device, operand, value, prefix "cmpxchg [rdi], ecx") + \
    EMU_CHECK(&device, operand, value, prefix "xadd [rdi], ecx"))

static test_result_t compare_exchange(void *context)
{
    (void)context;
    const uint64_t value = UINT64_C(0xf1e2d3c4b5a69780);
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    /* The accumulator matches in all sizes, then only in the lowest byte, then not. */
    const uint64_t accumulators[] = {value, UINT64_C(0x1122334455667780), 1};
    for (size_t i = 0; i < sizeof(accumulators) / sizeof(accumulators[0]); ++i) {
        device.regs.rax = accumulators[i];
        failures += EMU_CHECK(&device, &device.byte, value, "cmpxchg [rdi], cl");
        failures += EMU_CHECK(&device, &device.byte, value, "cmpxchg [rdi], cx");
        failures += PAIR(&device.dword, "");
        failures += PAIR(&device.dword, "lock ");
        failures += EMU_CHECK(&device, &device.qword, value, "cmpxchg [rdi], rcx");
        failures += EMU_CHECK(&device, &device.qword, value, "lock cmpxchg [rdi], rcx");
    }
    failures += EMU_CHECK(&device, &device.byte, value, "xadd [rdi], cl");
    failures += EMU_CHECK(&device, &device.byte, value, "xadd [rdi], cx");
    failures += EMU_CHECK(&device, &device.qword, value, "xadd [rdi], rcx");
    failures += EMU_CHECK(&device, &device.qword, value, "lock xadd [rdi], rcx");
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUX0015, compare_exchange, "CMPXCHG and XADD change a device",
                      MACHINE_SDM_2, "CMPXCHG, XADD");
