/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.10.1 supports the VP assist page register in HvSetVpRegisters. */
#include "tlfs/program.h"

TLFS_GUEST(TL0610)
{
    enum { NAME_ASSIST = 0x00090013 };
    ENABLE_HYPERCALLS();
    register_input(vp);
    register_name(vp, 0, NAME_ASSIST);
    store(INPUT(vp) + 32, PAGE(1) | ENABLE);
    store(INPUT(vp) + 40, 0);
    CHECK_EQ(STATUS(hypercall(CALL_SET_REGISTERS | CALL_REPS(1), INPUT(vp), 0)), 0);
    CHECK_EQ(rdmsr(MSR_ASSIST), PAGE(1) | ENABLE);
    CHECK_EQ(STATUS(get_registers(vp, 1)), 0);
    CHECK_EQ(load(OUTPUT(vp)), PAGE(1) | ENABLE);
}

TLFS_PROGRAM_TEST(TL0610, .privileges = TLFS_HV_ACCESS_HYPERCALL | TLFS_ACCESS_APIC,
                  .call_privileges = TLFS_ACCESS_VP_REGISTERS)

REGISTER_TLFS_TEST(TL0610, test,
                   "Child sets its VP assist page through the register",
                   TLFS_SPEC_V6_0B, "7.10.1");
