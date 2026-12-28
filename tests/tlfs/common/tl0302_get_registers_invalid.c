/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.10 rejects an invalid register name and an unknown VP index. */
#include "tlfs/program.h"

TLFS_GUEST(TL0302)
{
    ENABLE_HYPERCALLS();
    register_input(vp);
    register_name(vp, 0, REG_INVALID);
    uint64_t result = get_registers(vp, 1);
    NEED_CALL(result);
    CHECK_EQ(STATUS(result), INVALID_PARAMETER);
    register_name(vp, 0, REG_CR3);
    store32(INPUT(vp) + 8, 100);
    CHECK_EQ(STATUS(get_registers(vp, 1)), INVALID_VP_INDEX);
}

TLFS_PROGRAM_TEST(TL0302, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .call_privileges = TLFS_ACCESS_VP_REGISTERS)

REGISTER_TLFS_TEST(TL0302, test,
                   "HvGetVpRegisters rejects an invalid register name and an unknown VP index",
                   TLFS_SPEC_V6_0B, "7.10");
