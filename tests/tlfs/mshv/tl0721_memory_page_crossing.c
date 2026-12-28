/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 5.2 requires that a faulting write changes nothing. */
#include "tlfs/parent.h"

static test_result_t prepare(struct tlfs_parent *parent)
{
    PARENT_EQ(parent_map(parent, NO_RAM(0), ACCESS_READ | ACCESS_WRITE) != NULL, 1);
    PARENT_EQ(parent_map(parent, NO_RAM(1), ACCESS_READ) != NULL, 1);
    return TEST_PASS;
}

static test_result_t message(struct tlfs_parent *parent, unsigned vp,
                             const struct parent_message *message)
{
    uint32_t values[2];
    PARENT_EQ(message->type, MESSAGE_GPA_INTERCEPT);
    memcpy(&values[0], (void *)(uintptr_t)(parent->pages[0].userspace_addr + 4092), 4);
    memcpy(&values[1], (void *)(uintptr_t)parent->pages[1].userspace_addr, 4);
    PARENT_EQ(values[0], 0);
    PARENT_EQ(values[1], 0);
    ++parent->data->shared[0];
    PARENT_EQ(parent_map(parent, NO_RAM(1), ACCESS_READ | ACCESS_WRITE) != NULL, 1);
    (void)vp;
    return TEST_PASS;
}

TLFS_GUEST(TL0721)
{
    /* The write covers the end of a writable page and the start of a read only page. */
    store(NO_RAM(1) - 4, MARK(0));
    CHECK_EQ(SHARED[0], 1);
    CHECK_EQ(load(NO_RAM(1) - 4), MARK(0));
}

TLFS_PROGRAM_TEST(TL0721, .message = message, .prepare = prepare)

REGISTER_TLFS_TEST(TL0721, test,
                   "Write across a page boundary into a read only page changes neither page",
                   TLFS_SPEC_V6_0B, "5.2");
