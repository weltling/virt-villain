/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 6.1 accepts only execute access for a CPUID intercept. */
#include "tlfs/parent.h"

static test_result_t prepare(struct tlfs_parent *parent)
{
    PARENT_EQ(parent_intercept(parent, INTERCEPT_CPUID, ACCESS_WRITE, 1), INVALID_PARAMETER);
    PARENT_EQ(parent_intercept(parent, INTERCEPT_CPUID, ACCESS_READ, 1), INVALID_PARAMETER);
    PARENT_EQ(parent_intercept(parent, INTERCEPT_CPUID, ACCESS_EXECUTE, 1), 0);
    return TEST_PASS;
}

TLFS_GUEST(TL0683)
{
    /* The parent checks the calls before the VP starts. */
}

TLFS_PROGRAM_TEST(TL0683, .prepare = prepare)

REGISTER_TLFS_TEST(TL0683, test,
                   "CPUID intercept with read or write access is rejected",
                   TLFS_SPEC_V6_0B, "6.1");
