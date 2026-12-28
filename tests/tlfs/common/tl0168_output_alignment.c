/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.12 requires an output GPA that is aligned to 8 bytes. */
#include "tlfs/program.h"

TLFS_GUEST(TL0168)
{
    ENABLE_HYPERCALLS();
    register_input(vp);
    register_name(vp, 0, REG_CR3);
    register_name(vp, 1, REG_EFER);
    uint64_t result = hypercall(CALL_GET_REGISTERS | CALL_REPS(2), INPUT(vp),
                                OUTPUT(vp) + 4);
    NEED_CALL(result);
    CHECK_EQ(STATUS(result), INVALID_ALIGNMENT);
}

TLFS_PROGRAM_TEST(TL0168, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_VP_REGISTERS)

REGISTER_TLFS_TEST(TL0168, test, "Misaligned output GPA gives INVALID_ALIGNMENT",
                   TLFS_SPEC_V6_0B, "3.12");
