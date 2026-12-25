/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 7.10 returns HV_STATUS_ACCESS_DENIED without the AccessVpRegisters privilege.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0304)
{
    ENABLE_HYPERCALLS();
    wrmsr(MSR_KERNEL_GS, 0x1000);
    register_input(vp);
    register_name(vp, 0, REG_KERNEL_GS);
    store(INPUT(vp) + 32, 0x76543210);
    store(INPUT(vp) + 40, 0);
    uint64_t result = hypercall(CALL_SET_REGISTERS | CALL_REPS(1), INPUT(vp), 0);
    NEED_CALL(result);
    CHECK_EQ(STATUS(result), ACCESS_DENIED);
    CHECK_EQ(rdmsr(MSR_KERNEL_GS), 0x1000);
}

TLFS_PROGRAM_TEST(TL0304, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .withheld_calls = TLFS_ACCESS_VP_REGISTERS)

REGISTER_TLFS_TEST(TL0304, test, "HvSetVpRegisters returns ACCESS_DENIED without its privilege",
                   TLFS_SPEC_V6_0B, "7.10");
