/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.12 rejects a hypercall code that is not recognized. */
#include "tlfs/program.h"

TLFS_GUEST(TL0412)
{
    enum { CALL_UNASSIGNED = 0x0005 };
    ENABLE_HYPERCALLS();
    CHECK_EQ(STATUS(hypercall(CALL_UNASSIGNED | CALL_FAST, 0, 0)), INVALID_CODE);
}

TLFS_PROGRAM_TEST(TL0412, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0412, test,
                   "Unassigned fast code fails",
                   TLFS_SPEC_V6_0B, "3.12");
