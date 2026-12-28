/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 5.2 describes accesses to GPAs that are not mapped or that lack access. */
#include "tlfs/parent.h"

static test_result_t prepare(struct tlfs_parent *parent)
{
    enum { ACCESSED = 0x20 };
    const uint64_t entries[] = {PAGE(0) | PTE_RW, PAGE(1) | PTE_RW | ACCESSED};
    uint8_t *table = parent_map(parent, NO_RAM(2), ACCESS_READ);
    PARENT_EQ(table != NULL, 1);
    memcpy(table, entries, sizeof(entries));
    return TEST_PASS;
}

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)vp;
    (void)code;
    PARENT_EQ(parent_map(parent, NO_RAM(2), ACCESS_READ) != NULL, 1);
    return TEST_PASS;
}

static test_result_t message(struct tlfs_parent *parent, unsigned vp,
                             const struct parent_message *message)
{
    PARENT_EQ(message->type, MESSAGE_GPA_INTERCEPT);
    PARENT_EQ(message->memory.gpa / TLFS_STATE_PAGE, NO_RAM(2) / TLFS_STATE_PAGE);
    PARENT_EQ(message->header.intercept_access_type, HV_INTERCEPT_ACCESS_WRITE);
    PARENT_EQ(parent_map(parent, NO_RAM(2), ACCESS_READ | ACCESS_WRITE) != NULL, 1);
    ++parent->data->shared[0];
    (void)vp;
    return TEST_PASS;
}

TLFS_GUEST(TL0723)
{
    /* The page table of the window moves to a GPA without RAM. */
    store(TLFS_STATE_BASE + 2 * TLFS_STATE_PAGE + 8, NO_RAM(2) | PTE_RW);
    write_cr3(read_cr3());
    store(PAGE(0), MARK(0));
    /* The walk has to set the accessed bit of entry 0 and the dirty bit of entry 1. */
    CHECK_EQ(load(WINDOW(0)), MARK(0));
    CHECK_EQ(SHARED[0], 1);
    CHECK_EQ(load(NO_RAM(2)) & 0x60, 0x20);
    PARENT_CALL(0);
    write_cr3(read_cr3());
    store(WINDOW(1), MARK(1));
    CHECK_EQ(SHARED[0], 2);
    CHECK_EQ(load(NO_RAM(2) + 8) & 0x60, 0x60);
    CHECK_EQ(load(PAGE(1)), MARK(1));
}

TLFS_PROGRAM_TEST(TL0723, .message = message, .call = call, .prepare = prepare)

REGISTER_TLFS_TEST(TL0723, test,
                   "Accessed and dirty bit updates in a read only page table are reported",
                   TLFS_SPEC_V6_0B, "5.2");
