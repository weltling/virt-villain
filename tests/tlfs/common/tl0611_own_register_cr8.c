/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.10 lists the registers that a partition can access for its own VP. */
#include "tlfs/program.h"

TLFS_GUEST(TL0611)
{
    enum { NAME_CR8 = 0x00040004 };
    apic_enable();
    ENABLE_HYPERCALLS();
    register_input(vp);
    register_name(vp, 0, NAME_CR8);
    store(INPUT(vp) + 32, 9);
    store(INPUT(vp) + 40, 0);
    CHECK_EQ(STATUS(hypercall(CALL_SET_REGISTERS | CALL_REPS(1), INPUT(vp), 0)), 0);
    uint64_t cr8;
    __asm__ volatile ("mov %%cr8, %0" : "=r"(cr8));
    CHECK_EQ(cr8, 9);
    CHECK_EQ(apic_read(APIC_TPR), 0x90);
}

TLFS_PROGRAM_TEST(TL0611, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_VP_REGISTERS)

REGISTER_TLFS_TEST(TL0611, test,
                   "Child sets CR8 and the APIC TPR follows",
                   TLFS_SPEC_V6_0B, "7.10");
