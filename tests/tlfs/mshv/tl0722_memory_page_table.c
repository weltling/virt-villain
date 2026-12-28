/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 5.1 describes accesses to GPAs that are not mapped or that lack access. */
#include "tlfs/parent.h"

static test_result_t message(struct tlfs_parent *parent, unsigned vp,
                             const struct parent_message *message)
{
    const uint64_t entry = PAGE(0) | PTE_RW;
    PARENT_EQ(message->type, MESSAGE_UNMAPPED_GPA);
    PARENT_EQ(message->memory.gpa / TLFS_STATE_PAGE, NO_RAM(2) / TLFS_STATE_PAGE);
    uint8_t *table = parent_map(parent, NO_RAM(2), ACCESS_READ | ACCESS_WRITE);
    PARENT_EQ(table != NULL, 1);
    memcpy(table, &entry, sizeof(entry));
    ++parent->data->shared[0];
    (void)vp;
    return TEST_PASS;
}

TLFS_GUEST(TL0722)
{
    /* The page table of the window moves to a GPA without RAM. */
    store(TLFS_STATE_BASE + 2 * TLFS_STATE_PAGE + 8, NO_RAM(2) | PTE_RW);
    write_cr3(read_cr3());
    store(PAGE(0) + 8, MARK(0));
    CHECK_EQ(load(WINDOW(0) + 8), MARK(0));
    CHECK_EQ(SHARED[0], 1);
}

TLFS_PROGRAM_TEST(TL0722, .message = message)

REGISTER_TLFS_TEST(TL0722, test,
                   "Page table in an unmapped GPA reports the walk",
                   TLFS_SPEC_V6_0B, "5.1");
