/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.10 rejects a VTL that the VP does not have. */
#include "tlfs/program.h"

TLFS_GUEST(TL0619)
{
    ENABLE_HYPERCALLS();
    register_input(vp);
    /* Bit 4 states that the VTL field is valid. */
    store32(INPUT(vp) + 12, 0x11);
    register_name(vp, 0, REG_LSTAR);
    CHECK_NE(STATUS(get_registers(vp, 1)), 0);
    store32(INPUT(vp) + 12, 0x10);
    CHECK_EQ(STATUS(get_registers(vp, 1)), 0);
}

TLFS_PROGRAM_TEST(TL0619, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_VP_REGISTERS)

REGISTER_TLFS_TEST(TL0619, test,
                   "Child call with an invalid VTL fails",
                   TLFS_SPEC_V6_0B, "7.10");
