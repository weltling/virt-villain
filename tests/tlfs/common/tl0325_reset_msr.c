/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b appendix C performs a reboot operation that the hypervisor controls. */
#include "tlfs/program.h"

TLFS_GUEST(TL0325)
{
    CHECK_EQ(rdmsr(MSR_RESET), 0);
    /* The provider counts the request and lets the VP continue. */
    wrmsr(MSR_RESET, 1);
    CHECK_EQ(SHARED[SHARED_RESETS], 1);
}

TLFS_PROGRAM_TEST(TL0325, .privileges = TLFS_ACCESS_RESET)

REGISTER_TLFS_TEST(TL0325, test, "Reset MSR write requests a partition reset from the parent",
                   TLFS_SPEC_V6_0B, "App. C");
