/* SPDX-License-Identifier: Apache-2.0 */
/*
 * EMUA0008: Exclusive, atomic and cache instructions on a device.
 *
 * DDI0487 sections B2.2.6 and C3.2.17: a device may not support exclusive and
 * atomic accesses, which then raise a fault. DC ZVA always faults on Device
 * memory. A prefetch or a clean by address needs no access. Any of them may
 * work as on RAM or raise a fault without effects, and must not end the VM.
 */
#include "machine/emu.h"

static test_result_t atomic(void *context)
{
    (void)context;
    const uint64_t value = UINT64_C(0xf1e2d3c4b5a69780);
    struct emu_device device;
    unsigned failures = 0;
    EMU_OPEN(&device);
    const struct emu_operand *dword = &device.dword, *qword = &device.qword;
    failures += EMU_TRY(&device, dword, value, "ldxr w0, [x1]; clrex");
    failures += EMU_TRY(&device, qword, value, "ldaxr x0, [x1]; clrex");
    failures += EMU_TRY(&device, &device.block, value, "ldxp w0, w2, [x1]; clrex");
    failures += EMU_TRY(&device, dword, value, ".arch_extension lse; ldadd w2, w0, [x1]");
    failures += EMU_TRY(&device, dword, value, ".arch_extension lse; ldclral w2, w0, [x1]");
    failures += EMU_TRY(&device, qword, value, ".arch_extension lse; swp x2, x0, [x1]");
    failures += EMU_TRY(&device, dword, value, ".arch_extension lse; cas w0, w2, [x1]");
    failures += EMU_TRY(&device, dword, value, ".arch_extension lse; stset w2, [x1]");
    failures += EMU_TRY(&device, dword, value, "prfm pldl1keep, [x1]");
    failures += EMU_TRY(&device, dword, value, "dc cvac, x1");
    failures += EMU_TRY(&device, dword, value, "dc civac, x1");
    failures += EMU_TRY(&device, &device.block, value, "dc zva, x1");
    failures += EMU_CHECK(&device, dword, value, "ldr w0, [x1]");
    return failures ? TEST_FAIL : TEST_PASS;
}

REGISTER_MACHINE_TEST(EMUA0008, atomic, "Atomic and cache instructions do not end the VM",
                      MACHINE_ARM_ARM, "B2.2.6");
