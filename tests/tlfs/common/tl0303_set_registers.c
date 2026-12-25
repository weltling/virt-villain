/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.10 allows a partition with AccessVpRegisters to set its own registers. */
#include "tlfs/program.h"

TLFS_GUEST(TL0303)
{
    ENABLE_HYPERCALLS();
    wrmsr(MSR_KERNEL_GS, 0x1000);
    register_input(vp);
    register_name(vp, 0, REG_KERNEL_GS);
    store(INPUT(vp) + 32, 0x76543210);
    store(INPUT(vp) + 40, 0);
    uint64_t result = hypercall(CALL_SET_REGISTERS | CALL_REPS(1), INPUT(vp), 0);
    CHECK_EQ(STATUS(result), 0);
    CHECK_EQ(rdmsr(MSR_KERNEL_GS), 0x76543210);
}

TLFS_PROGRAM_TEST(TL0303, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_VP_REGISTERS)

REGISTER_TLFS_TEST(TL0303, test, "HvSetVpRegisters changes KernelGsBase of the caller",
                   TLFS_SPEC_V6_0B, "7.10");
