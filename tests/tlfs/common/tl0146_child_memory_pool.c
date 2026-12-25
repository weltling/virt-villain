/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 4.2.2 requires the AccessMemoryPool privilege for these calls. */
#include "tlfs/program.h"

TLFS_GUEST(TL0146)
{
    enum { CALL_DEPOSIT_MEMORY = 0x0048, CALL_WITHDRAW_MEMORY = 0x0049 };
    ENABLE_HYPERCALLS();
    store(PAGE(1), MARK(0));
    store(INPUT(vp), PARTITION_SELF);
    store(INPUT(vp) + 8, PAGE(1) >> 12);
    CHECK_NE(STATUS(hypercall(CALL_DEPOSIT_MEMORY | CALL_REPS(1), INPUT(vp), 0)), 0);
    CHECK_EQ(load(PAGE(1)), MARK(0));
    CHECK_NE(STATUS(hypercall(CALL_WITHDRAW_MEMORY | CALL_REPS(1), INPUT(vp), OUTPUT(vp))), 0);
}

TLFS_PROGRAM_TEST(TL0146, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .withheld_calls = TLFS_ACCESS_MEMORY_POOL)

REGISTER_TLFS_TEST(TL0146, test,
                   "HvDepositMemory and HvWithdrawMemory fail without AccessMemoryPool",
                   TLFS_SPEC_V6_0B, "4.2.2");
