/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 2.6 disables the hypercall page only when the guest OS ID becomes zero. */
#include "tlfs/program.h"

TLFS_GUEST(TL0544)
{
    enum { CALL_UNASSIGNED = 0x0005 };
    ENABLE_HYPERCALLS();
    for (unsigned i = 2; i < 100; ++i) {
        wrmsr(MSR_GUEST_OS_ID, i);
        CHECK_EQ(rdmsr(MSR_HYPERCALL) & ENABLE, ENABLE);
        CHECK_EQ(STATUS(hypercall(CALL_UNASSIGNED, 0, 0)), INVALID_CODE);
    }
}

TLFS_PROGRAM_TEST(TL0544, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0544, test,
                   "Changing a nonzero guest OS ID keeps the hypercall page enabled",
                   TLFS_SPEC_V6_0B, "2.6");
