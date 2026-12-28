/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.1 locks the TLB of a VP while the parent completes a memory intercept. */
#include "tlfs/parent.h"

static test_result_t message(struct tlfs_parent *parent, unsigned vp,
                             const struct parent_message *message)
{
    volatile uint64_t *shared = parent->data->shared;
    PARENT_EQ(message->type, MESSAGE_UNMAPPED_GPA);
    PARENT_EQ(vp, 1);
    /* The flush of the other VP must wait until this VP continues. */
    shared[0] = 1;
    usleep(100000);
    PARENT_EQ(shared[1], 0);
    PARENT_EQ(parent_map(parent, NO_RAM(0), ACCESS_READ) != NULL, 1);
    return TEST_PASS;
}

TLFS_GUEST(TL0731)
{
    if (vp == 0)
        ENABLE_HYPERCALLS();
    SYNC();
    if (vp == 1) {
        CHECK_EQ(load(NO_RAM(0)), 0);
        SHARED[2] = 1;
    } else {
        WAIT(SHARED[0]);
        CHECK_EQ(STATUS(flush_space(vp, read_cr3(), 0, 2)), 0);
        SHARED[1] = 1;
    }
    SYNC();
    CHECK_EQ(SHARED[1], 1);
}

TLFS_PROGRAM_TEST(TL0731, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH, .message = message)

REGISTER_TLFS_TEST(TL0731, test,
                   "Remote flush waits for a VP in a memory intercept",
                   TLFS_SPEC_V6_0B, "9.1");
