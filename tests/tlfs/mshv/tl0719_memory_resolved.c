/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 5.1 describes accesses to GPAs that are not mapped or that lack access. */
#include "tlfs/parent.h"

static test_result_t message(struct tlfs_parent *parent, unsigned vp,
                             const struct parent_message *message)
{
    const uint64_t value = MARK(1);
    unsigned count = (unsigned)parent->data->shared[0]++;
    PARENT_EQ(message->type, count ? MESSAGE_GPA_INTERCEPT : MESSAGE_UNMAPPED_GPA);
    uint8_t *page = parent_map(parent, NO_RAM(0), count ? ACCESS_READ | ACCESS_WRITE : ACCESS_READ);
    PARENT_EQ(page != NULL, 1);
    if (!count)
        memcpy(page + 8, &value, sizeof(value));
    (void)vp;
    return TEST_PASS;
}

TLFS_GUEST(TL0719)
{
    CHECK_EQ(load(NO_RAM(0) + 8), MARK(1));
    CHECK_EQ(SHARED[0], 1);
    store(NO_RAM(0) + 8, MARK(2));
    CHECK_EQ(SHARED[0], 2);
    CHECK_EQ(load(NO_RAM(0) + 8), MARK(2));
    store(NO_RAM(0) + 16, MARK(3));
    CHECK_EQ(SHARED[0], 2);
}

TLFS_PROGRAM_TEST(TL0719, .message = message)

REGISTER_TLFS_TEST(TL0719, test,
                   "Mapping the page and making it writable completes the access",
                   TLFS_SPEC_V6_0B, "5.1");
