/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.10 returns the state of the calling VP in the order of the name list. */
#include "tlfs/program.h"

TLFS_GUEST(TL0300)
{
    ENABLE_HYPERCALLS();
    wrmsr(MSR_STAR, UINT64_C(0x0010000800000000));
    wrmsr(MSR_LSTAR, 0x12345678);
    wrmsr(MSR_SFMASK, 0x4700);
    wrmsr(MSR_KERNEL_GS, 0x76543210);
    register_input(vp);
    register_name(vp, 0, REG_CR3);
    register_name(vp, 1, REG_EFER);
    register_name(vp, 2, REG_STAR);
    register_name(vp, 3, REG_LSTAR);
    register_name(vp, 4, REG_SFMASK);
    register_name(vp, 5, REG_KERNEL_GS);
    uint64_t result = get_registers(vp, 6);
    NEED_CALL(result);
    CHECK_EQ(STATUS(result), 0);
    CHECK_EQ(REPS(result), 6);
    CHECK_EQ(load(OUTPUT(vp)), read_cr3());
    CHECK_EQ(load(OUTPUT(vp) + 16), rdmsr(MSR_EFER));
    CHECK_EQ(load(OUTPUT(vp) + 32), rdmsr(MSR_STAR));
    CHECK_EQ(load(OUTPUT(vp) + 48), rdmsr(MSR_LSTAR));
    CHECK_EQ(load(OUTPUT(vp) + 64), rdmsr(MSR_SFMASK));
    CHECK_EQ(load(OUTPUT(vp) + 80), rdmsr(MSR_KERNEL_GS));
}

TLFS_PROGRAM_TEST(TL0300, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_VP_REGISTERS)

REGISTER_TLFS_TEST(TL0300, test, "HvGetVpRegisters matches direct reads of CR3 and system MSRs",
                   TLFS_SPEC_V6_0B, "7.10");
