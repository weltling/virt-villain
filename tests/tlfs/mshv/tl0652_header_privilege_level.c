/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 13.2 defines the header of the intercept messages. */
#include "tlfs/parent.h"

enum { LEAF = 0x80000002 };

static test_result_t prepare(struct tlfs_parent *parent)
{
    PARENT_EQ(parent_intercept(parent, INTERCEPT_CPUID, ACCESS_EXECUTE, LEAF), 0);
    return TEST_PASS;
}

static test_result_t message(struct tlfs_parent *parent, unsigned vp,
                             const struct parent_message *message)
{
    PARENT_EQ(message->type, MESSAGE_CPUID);
    PARENT_EQ(message->header.execution_state & STATE_CPL, parent->data->shared[0]++ ? 0 : 3);
    return parent_skip(parent, vp, message);
}

TLFS_GUEST(TL0652)
{
    CHECK_EQ(TRY_USER(state, "cpuid", LEAF), 0);
    CHECK_EQ(SHARED[0], 1);
    uint32_t regs[4];
    cpuid(LEAF, regs);
    CHECK_EQ(SHARED[0], 2);
}

TLFS_PROGRAM_TEST(TL0652, .user = true, .message = message, .prepare = prepare)

REGISTER_TLFS_TEST(TL0652, test,
                   "Header reports CPL 3 in user mode and CPL 0 in kernel mode",
                   TLFS_SPEC_V6_0B, "13.2");
