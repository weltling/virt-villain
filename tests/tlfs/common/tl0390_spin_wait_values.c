/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 14.5 returns only HV_STATUS_SUCCESS because the call is advisory. */
#include "tlfs/program.h"

TLFS_GUEST(TL0390)
{
    ENABLE_HYPERCALLS();
    for (unsigned bit = 0; bit < 32; ++bit) {
        CHECK_EQ(STATUS(hypercall(CALL_SPIN_WAIT | CALL_FAST, UINT64_C(1) << bit, 0)), 0);
        CHECK_EQ(STATUS(hypercall(CALL_SPIN_WAIT | CALL_FAST, (UINT64_C(1) << bit) - 1, 0)), 0);
    }
    CHECK_EQ(STATUS(hypercall(CALL_SPIN_WAIT | CALL_FAST, UINT32_MAX, 0)), 0);
}

TLFS_PROGRAM_TEST(TL0390, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_SPIN_WAIT)

REGISTER_TLFS_TEST(TL0390, test,
                   "HvNotifyLongSpinWait succeeds for every boundary value",
                   TLFS_SPEC_V6_0B, "14.5");
