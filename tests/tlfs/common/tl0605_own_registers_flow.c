/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.10 lists the registers that a partition can access for its own VP. */
#include "tlfs/program.h"

TLFS_GUEST(TL0605)
{
    enum { NAME_RSP = 0x00020004, NAME_RIP = 0x00020010, NAME_RFLAGS = 0x00020011 };
    ENABLE_HYPERCALLS();
    register_input(vp);
    uint64_t rsp;
    __asm__ ("mov %%rsp, %0" : "=r"(rsp));
    register_name(vp, 0, NAME_RSP);
    register_name(vp, 1, NAME_RIP);
    register_name(vp, 2, NAME_RFLAGS);
    CHECK_EQ(STATUS(get_registers(vp, 3)), 0);
    /* The CALL and the red zone move RSP. */
    CHECK_LE(load(OUTPUT(vp)), rsp);
    CHECK_GE(load(OUTPUT(vp)) + TLFS_STATE_PAGE / 4, rsp);
    CHECK_EQ(load(OUTPUT(vp) + 16) & ~UINT64_C(0xfff), TLFS_HYPERCALL_PAGE);
    CHECK_EQ(load(OUTPUT(vp) + 32) & 0x202, 2);
}

TLFS_PROGRAM_TEST(TL0605, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_VP_REGISTERS)

REGISTER_TLFS_TEST(TL0605, test,
                   "Child reads RSP, RIP and RFLAGS of its own VP",
                   TLFS_SPEC_V6_0B, "7.10");
