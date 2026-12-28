/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 6.1 suspends only the VP that caused the intercept. */
#include "tlfs/parent.h"

static test_result_t message(struct tlfs_parent *parent, unsigned vp,
                             const struct parent_message *message)
{
    volatile uint64_t *shared = parent->data->shared;
    PARENT_EQ(message->type, MESSAGE_UNMAPPED_GPA);
    PARENT_EQ(vp, 0);
    /* The other VP makes progress while this one is stopped. */
    for (unsigned i = 0; i < 10; ++i) {
        uint64_t before = shared[0];
        usleep(10000);
        PARENT_EQ(shared[0] > before, 1);
    }
    PARENT_EQ(shared[1], 0);
    PARENT_EQ(parent_map(parent, NO_RAM(0), ACCESS_READ) != NULL, 1);
    return TEST_PASS;
}

TLFS_GUEST(TL0725)
{
    SYNC();
    if (vp == 0) {
        CHECK_EQ(load(NO_RAM(0)), 0);
        SHARED[1] = 1;
    } else {
        while (!SHARED[1])
            ++SHARED[0];
    }
}

TLFS_PROGRAM_TEST(TL0725, .vps = 2, .message = message)

REGISTER_TLFS_TEST(TL0725, test,
                   "Intercept suspends only the VP that caused it",
                   TLFS_SPEC_V6_0B, "6.1");
