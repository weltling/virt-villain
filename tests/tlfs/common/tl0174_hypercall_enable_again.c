/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.13 enables the hypercall page whenever a guest OS ID is present. */
#include "tlfs/program.h"

TLFS_GUEST(TL0174)
{
    enum { CALL_UNASSIGNED = 0x0005 };
    ENABLE_HYPERCALLS();
    wrmsr(MSR_GUEST_OS_ID, 0);
    CHECK_EQ(rdmsr(MSR_HYPERCALL) & ENABLE, 0);
    ENABLE_HYPERCALLS();
    CHECK_EQ(STATUS(hypercall(CALL_UNASSIGNED, 0, 0)), INVALID_CODE);
}

TLFS_PROGRAM_TEST(TL0174, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0174, test, "Hypercall page can be enabled again with a new guest OS ID",
                   TLFS_SPEC_V6_0B, "3.13");
