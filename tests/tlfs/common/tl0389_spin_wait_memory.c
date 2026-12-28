/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.7 defines the input block of the call. */
#include "tlfs/program.h"

TLFS_GUEST(TL0389)
{
    ENABLE_HYPERCALLS();
    store(INPUT(vp), 1);
    CHECK_EQ(STATUS(hypercall(CALL_SPIN_WAIT, INPUT(vp), 0)), 0);
}

TLFS_PROGRAM_TEST(TL0389, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_SPIN_WAIT)

REGISTER_TLFS_TEST(TL0389, test,
                   "HvNotifyLongSpinWait takes its input in memory",
                   TLFS_SPEC_V6_0B, "3.7");
