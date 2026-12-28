/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 15.13 lists the parent intercepts of control register accesses. */
#include "tlfs/parent.h"

static test_result_t prepare(struct tlfs_parent *parent)
{
    PARENT_TRY(parent_set(parent, 1, REG_CR0_MASK, UINT64_MAX));
    return parent_set(parent, 1, REG_CR_INTERCEPT, 1);
}

static test_result_t message(struct tlfs_parent *parent, unsigned vp,
                             const struct parent_message *message)
{
    PARENT_EQ(message->type, MESSAGE_REGISTER);
    PARENT_EQ(vp, 1);
    ++parent->data->shared[0];
    return parent_skip(parent, vp, message);
}

TLFS_GUEST(TL1344)
{
    enum { CR0_AM = 1 << 18 };
    uint64_t cr0;
    __asm__ volatile ("mov %%cr0, %0" : "=r"(cr0));
    __asm__ volatile ("mov %0, %%cr0" :: "r"(cr0 | CR0_AM));
    SYNC();
    CHECK_EQ(SHARED[0], 1);
}

TLFS_PROGRAM_TEST(TL1344, .vps = 2, .message = message, .prepare = prepare)

REGISTER_TLFS_TEST(TL1344, test,
                   "Control register intercept applies only to its own VP",
                   TLFS_SPEC_V6_0B, "15.13");
