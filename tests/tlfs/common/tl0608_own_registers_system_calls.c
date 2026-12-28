/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.10 lists the registers that a partition can access for its own VP. */
#include "tlfs/program.h"

TLFS_GUEST(TL0608)
{
    enum { NAME_CSTAR = 0x0008000a, MSR_CSTAR = 0xc0000083 };
    wrmsr(MSR_STAR, MARK(0));
    wrmsr(MSR_LSTAR, 0x1000);
    wrmsr(MSR_CSTAR, 0x2000);
    wrmsr(MSR_SFMASK, 0x700);
    wrmsr(MSR_KERNEL_GS, 0x3000);
    ENABLE_HYPERCALLS();
    register_input(vp);
    register_name(vp, 0, REG_STAR);
    register_name(vp, 1, REG_LSTAR);
    register_name(vp, 2, NAME_CSTAR);
    register_name(vp, 3, REG_SFMASK);
    CHECK_EQ(STATUS(get_registers(vp, 4)), 0);
    CHECK_EQ(load(OUTPUT(vp)), MARK(0));
    CHECK_EQ(load(OUTPUT(vp) + 16), 0x1000);
    CHECK_EQ(load(OUTPUT(vp) + 32), 0x2000);
    CHECK_EQ(load(OUTPUT(vp) + 48), 0x700);
}

TLFS_PROGRAM_TEST(TL0608, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_VP_REGISTERS)

REGISTER_TLFS_TEST(TL0608, test,
                   "Child reads the system call MSRs by register name",
                   TLFS_SPEC_V6_0B, "7.10");
