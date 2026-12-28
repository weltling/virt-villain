/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.10 lists the registers that a partition can access for its own VP. */
#include "tlfs/program.h"

TLFS_GUEST(TL0612)
{
    enum { NAME_CSTAR = 0x0008000a, MSR_CSTAR = 0xc0000083 };
    ENABLE_HYPERCALLS();
    register_input(vp);
    register_name(vp, 0, REG_LSTAR);
    store(INPUT(vp) + 32, UINT64_C(0xffff800000001000));
    store(INPUT(vp) + 40, 0);
    CHECK_EQ(STATUS(hypercall(CALL_SET_REGISTERS | CALL_REPS(1), INPUT(vp), 0)), 0);
    register_name(vp, 0, NAME_CSTAR);
    store(INPUT(vp) + 32, UINT64_C(0xffff800000002000));
    store(INPUT(vp) + 40, 0);
    CHECK_EQ(STATUS(hypercall(CALL_SET_REGISTERS | CALL_REPS(1), INPUT(vp), 0)), 0);
    register_name(vp, 0, REG_STAR);
    store(INPUT(vp) + 32, MARK(0));
    store(INPUT(vp) + 40, 0);
    CHECK_EQ(STATUS(hypercall(CALL_SET_REGISTERS | CALL_REPS(1), INPUT(vp), 0)), 0);
    CHECK_EQ(rdmsr(MSR_LSTAR), UINT64_C(0xffff800000001000));
    CHECK_EQ(rdmsr(MSR_CSTAR), UINT64_C(0xffff800000002000));
    CHECK_EQ(rdmsr(MSR_STAR), MARK(0));
}

TLFS_PROGRAM_TEST(TL0612, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_VP_REGISTERS)

REGISTER_TLFS_TEST(TL0612, test,
                   "Child sets the system call registers and the MSRs follow",
                   TLFS_SPEC_V6_0B, "7.10");
