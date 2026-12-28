/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.10 restricts a child to the registers of its own VP. */
#include "tlfs/program.h"

TLFS_GUEST(TL0614)
{
    if (vp == 0) {
        ENABLE_HYPERCALLS();
        wrmsr(MSR_KERNEL_GS, 0x1000);
        register_input(vp);
        store(INPUT(vp) + 8, 1);
        register_name(vp, 0, REG_KERNEL_GS);
        CHECK_NE(STATUS(get_registers(vp, 1)), 0);
        store(INPUT(vp) + 32, 0x2000);
        store(INPUT(vp) + 40, 0);
        CHECK_NE(STATUS(hypercall(CALL_SET_REGISTERS | CALL_REPS(1), INPUT(vp), 0)), 0);
    }
    SYNC();
    CHECK_NE(rdmsr(MSR_KERNEL_GS), 0x2000);
}

TLFS_PROGRAM_TEST(TL0614, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_VP_REGISTERS)

REGISTER_TLFS_TEST(TL0614, test,
                   "Child cannot reach the registers of its other VP",
                   TLFS_SPEC_V6_0B, "7.10");
