/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 6.1 suspends only the VP that caused the intercept. */
#include "tlfs/parent.h"

enum { UNKNOWN_MSR = 0x12345 };

static test_result_t prepare(struct tlfs_parent *parent)
{
    PARENT_EQ(parent_intercept(parent, INTERCEPT_MSR, ACCESS_READ | ACCESS_WRITE, 0), 0);
    return TEST_PASS;
}

/* Waits until both VPs are in the same intercept. */
static test_result_t message(struct tlfs_parent *parent, unsigned vp,
                             const struct parent_message *message)
{
    volatile uint64_t *shared = parent->data->shared;
    PARENT_EQ(message->type, MESSAGE_MSR);
    PARENT_EQ(message->msr.rax & 0xff, vp);
    uint64_t round = ++shared[vp];
    while (shared[!vp] < round && !tlfs_stopping())
        usleep(100);
    PARENT_EQ(shared[!vp] >= round, 1);
    return parent_skip(parent, vp, message);
}

TLFS_GUEST(TL0674)
{
    for (unsigned i = 0; i < 100; ++i) {
        SYNC();
        wrmsr(UNKNOWN_MSR, vp);
    }
    CHECK_EQ(SHARED[vp], 100);
}

TLFS_PROGRAM_TEST(TL0674, .vps = 2, .message = message, .prepare = prepare)

REGISTER_TLFS_TEST(TL0674, test,
                   "Both VPs can wait in an MSR intercept at the same time",
                   TLFS_SPEC_V6_0B, "6.1");
