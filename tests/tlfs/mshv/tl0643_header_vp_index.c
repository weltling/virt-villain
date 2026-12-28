/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 13.2 defines the header of the intercept messages. */
#include "tlfs/parent.h"

enum { PORT = 0x90 };

static test_result_t prepare(struct tlfs_parent *parent)
{
    PARENT_EQ(parent_intercept(parent, INTERCEPT_IO_PORT, ACCESS_READ | ACCESS_WRITE, PORT), 0);
    return TEST_PASS;
}

static test_result_t message(struct tlfs_parent *parent, unsigned vp,
                             const struct parent_message *message)
{
    PARENT_EQ(message->header.vp_index, vp);
    PARENT_EQ(message->io.rax & 0xff, vp);
    ++parent->data->shared[vp];
    return parent_skip(parent, vp, message);
}

TLFS_GUEST(TL0643)
{
    port_out(1, PORT, vp);
    CHECK_EQ(SHARED[vp], 1);
}

TLFS_PROGRAM_TEST(TL0643, .vps = 2, .message = message, .prepare = prepare)

REGISTER_TLFS_TEST(TL0643, test,
                   "Header reports the index of the VP that caused the intercept",
                   TLFS_SPEC_V6_0B, "13.2");
