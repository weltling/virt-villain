/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.10 lists the registers that a partition can access for its own VP. */
#include "tlfs/program.h"

TLFS_GUEST(TL0606)
{
    enum { NAME_CR0 = 0x00040000, NAME_CR8 = 0x00040004, NAME_DR6 = 0x00050004 };
    uint64_t cr0, cr8 = 5, dr6, dr7;
    __asm__ volatile ("mov %0, %%cr8" :: "r"(cr8));
    __asm__ volatile ("mov %%cr0, %0; mov %%dr6, %1; mov %%dr7, %2"
                      : "=r"(cr0), "=r"(dr6), "=r"(dr7));
    ENABLE_HYPERCALLS();
    register_input(vp);
    register_name(vp, 0, NAME_CR0);
    register_name(vp, 1, REG_CR3);
    register_name(vp, 2, REG_CR3 + 1);
    register_name(vp, 3, NAME_CR8);
    register_name(vp, 4, NAME_DR6);
    register_name(vp, 5, NAME_DR6 + 1);
    CHECK_EQ(STATUS(get_registers(vp, 6)), 0);
    CHECK_EQ(load(OUTPUT(vp)), cr0);
    CHECK_EQ(load(OUTPUT(vp) + 16), read_cr3());
    CHECK_EQ(load(OUTPUT(vp) + 32), read_cr4());
    CHECK_EQ(load(OUTPUT(vp) + 48), cr8);
    CHECK_EQ(load(OUTPUT(vp) + 64), dr6);
    CHECK_EQ(load(OUTPUT(vp) + 80), dr7);
}

TLFS_PROGRAM_TEST(TL0606, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_VP_REGISTERS)

REGISTER_TLFS_TEST(TL0606, test,
                   "Child reads the control and debug registers of its own VP",
                   TLFS_SPEC_V6_0B, "7.10");
