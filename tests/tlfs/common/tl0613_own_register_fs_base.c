/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.10 lists the registers that a partition can access for its own VP. */
#include "tlfs/program.h"

TLFS_GUEST(TL0613)
{
    enum { NAME_FS = 0x00060004, MSR_FS_BASE = 0xc0000100 };
    ENABLE_HYPERCALLS();
    register_input(vp);
    register_name(vp, 0, NAME_FS);
    CHECK_EQ(STATUS(get_registers(vp, 1)), 0);
    uint64_t attributes = load(OUTPUT(vp) + 8);
    store(INPUT(vp) + 32, UINT64_C(0xffff800000003000));
    store(INPUT(vp) + 40, attributes);
    CHECK_EQ(STATUS(hypercall(CALL_SET_REGISTERS | CALL_REPS(1), INPUT(vp), 0)), 0);
    CHECK_EQ(rdmsr(MSR_FS_BASE), UINT64_C(0xffff800000003000));
}

TLFS_PROGRAM_TEST(TL0613, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_VP_REGISTERS)

REGISTER_TLFS_TEST(TL0613, test,
                   "Child sets the FS base and the MSR follows",
                   TLFS_SPEC_V6_0B, "7.10");
