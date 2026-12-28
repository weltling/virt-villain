/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 8.13 describes how the parent intercepts exceptions. */
#include "tlfs/parent.h"

static test_result_t prepare(struct tlfs_parent *parent)
{
    PARENT_EQ(parent_intercept(parent, INTERCEPT_EXCEPTION, ACCESS_EXECUTE, 3), 0);
    return TEST_PASS;
}

TLFS_GUEST(TL0705)
{
    /* A message would end the test. */
    state->fault = 0;
    TRY("int3", :: TRY_INPUT : "r11", "memory", "cc");
    CHECK_FAULT(state->fault, 3);
}

TLFS_PROGRAM_TEST(TL0705, .prepare = prepare)

REGISTER_TLFS_TEST(TL0705, test,
                   "INT3 does not trigger an exception intercept",
                   TLFS_SPEC_V6_0B, "8.13");
