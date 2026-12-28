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
    unsigned compatibility = (unsigned)parent->data->shared[0]++;
    const struct hv_x64_segment_register cs = message->header.cs;
    PARENT_EQ(cs.selector, compatibility ? 0x20 : 0x08);
    PARENT_EQ(cs.base, 0);
    PARENT_EQ(cs.attributes & 0xf0ff, compatibility ? 0xc09b : 0xa09b);
    PARENT_EQ(message->header.execution_state & STATE_EFER_LMA, STATE_EFER_LMA);
    return parent_skip(parent, vp, message);
}

TLFS_GUEST(TL0661)
{
    /* OUT with AL to the port, followed by RET. */
    store32(PAGE(0), 0xc390e6);
    port_out(1, PORT, 0);
    call32(state, PAGE(0), 0);
    CHECK_EQ(SHARED[0], 2);
}

TLFS_PROGRAM_TEST(TL0661, .message = message, .prepare = prepare)

REGISTER_TLFS_TEST(TL0661, test,
                   "Header reports the code segment in 64 bit and compatibility mode",
                   TLFS_SPEC_V6_0B, "13.2");
