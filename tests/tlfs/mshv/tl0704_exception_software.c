/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 8.13 describes how the parent intercepts exceptions. */
#include "tlfs/parent.h"

static test_result_t prepare(struct tlfs_parent *parent)
{
    PARENT_EQ(parent_intercept(parent, INTERCEPT_EXCEPTION, ACCESS_EXECUTE, 1), 0);
    PARENT_EQ(parent_intercept(parent, INTERCEPT_EXCEPTION, ACCESS_EXECUTE, 3), 0);
    PARENT_EQ(parent_intercept(parent, INTERCEPT_EXCEPTION, ACCESS_EXECUTE, 4), 0);
    PARENT_EQ(parent_intercept(parent, INTERCEPT_EXCEPTION, ACCESS_EXECUTE, 6), 0);
    return TEST_PASS;
}

TLFS_GUEST(TL0704)
{
#define EXPECT_VECTOR(vector, instruction) do { \
        state->fault = 0; \
        TRY(instruction, :: TRY_INPUT : "r11", "memory", "cc"); \
        CHECK_FAULT(state->fault, (vector)); \
    } while (0)
        /* A message would end the test. */
        /* The two byte form of INT 3. */
        EXPECT_VECTOR(3, ".byte 0xcd, 3");
        EXPECT_VECTOR(4, "int $4");
        EXPECT_VECTOR(1, "int $1");
        EXPECT_VECTOR(6, "int $6");
}

TLFS_PROGRAM_TEST(TL0704, .prepare = prepare)

REGISTER_TLFS_TEST(TL0704, test,
                   "INT n does not trigger an exception intercept",
                   TLFS_SPEC_V6_0B, "8.13");
