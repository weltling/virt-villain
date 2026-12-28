/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.10 lists the registers that a partition can access for its own VP. */
#include "tlfs/program.h"

TLFS_GUEST(TL0615)
{
    enum { NAME_CLOCK = 0x00090004, NAME_SVERSION = 0x000a0011 };
    ENABLE_HYPERCALLS();
    register_input(vp);
    register_name(vp, 0, NAME_CLOCK);
    store(INPUT(vp) + 32, 0);
    store(INPUT(vp) + 40, 0);
    CHECK_NE(STATUS(hypercall(CALL_SET_REGISTERS | CALL_REPS(1), INPUT(vp), 0)), 0);
    register_name(vp, 0, NAME_SVERSION);
    store(INPUT(vp) + 32, 0);
    store(INPUT(vp) + 40, 0);
    CHECK_NE(STATUS(hypercall(CALL_SET_REGISTERS | CALL_REPS(1), INPUT(vp), 0)), 0);
}

TLFS_PROGRAM_TEST(TL0615, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_VP_REGISTERS)

REGISTER_TLFS_TEST(TL0615, test,
                   "Child cannot set registers outside of the permitted list",
                   TLFS_SPEC_V6_0B, "7.10");
