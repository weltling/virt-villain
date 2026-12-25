/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 3.13 places the hypercall page anywhere in the GPA space, preferably without
 * RAM.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0179)
{
    enum { CALL_UNASSIGNED = 0x0005 };
    wrmsr(MSR_GUEST_OS_ID, OS_ID);
    CHECK_FAULT(try_wrmsr(state, MSR_HYPERCALL, NO_RAM(0) | ENABLE), 0);
    CHECK_EQ(STATUS(hypercall_at(NO_RAM(0), CALL_UNASSIGNED, 0, 0)), INVALID_CODE);
}

TLFS_PROGRAM_TEST(TL0179, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0179, test, "Hypercall page works at a GPA without RAM",
                   TLFS_SPEC_V6_0B, "3.13");
