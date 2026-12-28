/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.2 reports how many elements were processed before an error. */
#include "tlfs/program.h"

TLFS_GUEST(TL0154)
{
    ENABLE_HYPERCALLS();
    register_input(vp);
    register_name(vp, 0, REG_CR3);
    register_name(vp, 1, REG_EFER);
    register_name(vp, 2, REG_INVALID);
    register_name(vp, 3, REG_CR3);
    uint64_t result = get_registers(vp, 4);
    NEED_CALL(result);
    CHECK_EQ(STATUS(result), INVALID_PARAMETER);
    CHECK_EQ(REPS(result), 2);
}

TLFS_PROGRAM_TEST(TL0154, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_VP_REGISTERS)

REGISTER_TLFS_TEST(TL0154, test,
                   "List with an invalid element reports the reps completed before it",
                   TLFS_SPEC_V6_0B, "3.2");
