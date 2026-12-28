/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.10 rejects values that the register cannot hold. */
#include "tlfs/program.h"

TLFS_GUEST(TL0616)
{
    ENABLE_HYPERCALLS();
    register_input(vp);
    register_name(vp, 0, REG_LSTAR);
    store(INPUT(vp) + 32, UINT64_C(0x0000800000000000));
    store(INPUT(vp) + 40, 0);
    CHECK_NE(STATUS(hypercall(CALL_SET_REGISTERS | CALL_REPS(1), INPUT(vp), 0)), 0);
    register_name(vp, 0, REG_CR3 + 2);
    store(INPUT(vp) + 32, 16);
    store(INPUT(vp) + 40, 0);
    CHECK_NE(STATUS(hypercall(CALL_SET_REGISTERS | CALL_REPS(1), INPUT(vp), 0)), 0);
    register_name(vp, 0, REG_CR3 + 1);
    store(INPUT(vp) + 32, read_cr4() | UINT64_C(1) << 32);
    store(INPUT(vp) + 40, 0);
    CHECK_NE(STATUS(hypercall(CALL_SET_REGISTERS | CALL_REPS(1), INPUT(vp), 0)), 0);
    CHECK_EQ(read_cr4() >> 32, 0);
}

TLFS_PROGRAM_TEST(TL0616, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_VP_REGISTERS)

REGISTER_TLFS_TEST(TL0616, test,
                   "Child cannot set register values with reserved bits",
                   TLFS_SPEC_V6_0B, "7.10");
