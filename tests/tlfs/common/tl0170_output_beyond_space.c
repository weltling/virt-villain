/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.12 requires an output GPA within the GPA space. */
#include "tlfs/program.h"

TLFS_GUEST(TL0170)
{
    ENABLE_HYPERCALLS();
    register_input(vp);
    register_name(vp, 0, REG_CR3);
    register_name(vp, 1, REG_EFER);
    uint64_t result = hypercall(CALL_GET_REGISTERS | CALL_REPS(2), INPUT(vp),
                                GPA_LIMIT);
    NEED_CALL(result);
    CHECK_EQ(STATUS(result), INVALID_ALIGNMENT);
}

TLFS_PROGRAM_TEST(TL0170, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_VP_REGISTERS)

REGISTER_TLFS_TEST(TL0170, test, "Output GPA beyond the GPA space gives INVALID_ALIGNMENT",
                   TLFS_SPEC_V6_0B, "3.12");
