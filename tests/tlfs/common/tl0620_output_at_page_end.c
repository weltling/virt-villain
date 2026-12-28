/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.6 allows output that does not cross a page boundary. */
#include "tlfs/program.h"

TLFS_GUEST(TL0620)
{
    ENABLE_HYPERCALLS();
    register_input(vp);
    wrmsr(MSR_LSTAR, 0x1000);
    wrmsr(MSR_SFMASK, 0x700);
    register_name(vp, 0, REG_LSTAR);
    register_name(vp, 1, REG_SFMASK);
    CHECK_EQ(STATUS(hypercall(CALL_GET_REGISTERS | CALL_REPS(2), INPUT(vp), PAGE(1) - 32)), 0);
    CHECK_EQ(load(PAGE(1) - 32), 0x1000);
    CHECK_EQ(load(PAGE(1) - 16), 0x700);
    CHECK_EQ(load(PAGE(1)), 0);
}

TLFS_PROGRAM_TEST(TL0620, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_VP_REGISTERS)

REGISTER_TLFS_TEST(TL0620, test,
                   "Child output list ends exactly at the page end",
                   TLFS_SPEC_V6_0B, "3.6");
