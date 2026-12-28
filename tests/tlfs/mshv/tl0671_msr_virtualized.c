/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 8.10 describes how the parent intercepts MSR accesses. */
#include "tlfs/parent.h"

static test_result_t prepare(struct tlfs_parent *parent)
{
    PARENT_EQ(parent_intercept(parent, INTERCEPT_MSR, ACCESS_READ | ACCESS_WRITE, 0), 0);
    return TEST_PASS;
}

TLFS_GUEST(TL0671)
{
    /* The hypervisor handles these MSRs. A message would end the test. */
    CHECK_EQ(rdmsr(MSR_VP_INDEX), 0);
    CHECK_NE(rdmsr(MSR_CLOCK), 0);
    wrmsr(MSR_LSTAR, 0x1000);
    CHECK_EQ(rdmsr(MSR_LSTAR), 0x1000);
    uint64_t pat = rdmsr(MSR_PAT);
    wrmsr(MSR_PAT, pat);
    CHECK_EQ(rdmsr(MSR_PAT), pat);
}

TLFS_PROGRAM_TEST(TL0671, .privileges = TLFS_ACCESS_CLOCK, .prepare = prepare)

REGISTER_TLFS_TEST(TL0671, test,
                   "MSR that the hypervisor virtualizes is not intercepted",
                   TLFS_SPEC_V6_0B, "8.10");
