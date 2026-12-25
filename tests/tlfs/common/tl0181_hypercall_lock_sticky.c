/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.13 clears the lock bit only with a system reset. */
#include "tlfs/program.h"

TLFS_GUEST(TL0181)
{
    enum { LOCKED = 2 };
    wrmsr(MSR_GUEST_OS_ID, OS_ID);
    wrmsr(MSR_HYPERCALL, TLFS_HYPERCALL_PAGE | LOCKED | ENABLE);
    /* The write can fail with #GP or be ignored. */
    try_wrmsr(state, MSR_HYPERCALL, 0);
    CHECK_EQ(rdmsr(MSR_HYPERCALL) & LOCKED, LOCKED);
}

TLFS_PROGRAM_TEST(TL0181, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .features = TLFS_FEATURE_HYPERCALL_LOCK)

REGISTER_TLFS_TEST(TL0181, test,
                   "Locked hypercall MSR keeps the lock bit when the guest writes zero",
                   TLFS_SPEC_V6_0B, "3.13");
