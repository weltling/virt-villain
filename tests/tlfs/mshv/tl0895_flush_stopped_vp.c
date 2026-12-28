/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.1 completes a flush unless the TLB of the target is locked. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)code;
    /* A port intercept does not lock the TLB of this VP. */
    (void)vp;
    parent->data->shared[0] = 1;
    for (unsigned i = 0; i < 2000 && !parent->data->shared[1]; ++i)
        usleep(1000);
    PARENT_EQ(parent->data->shared[1], 1);
    return TEST_PASS;
}

TLFS_GUEST(TL0895)
{
    if (vp == 0)
        ENABLE_HYPERCALLS();
    SYNC();
    if (vp == 1) {
        PARENT_CALL(0);
    } else {
        WAIT(SHARED[0]);
        CHECK_EQ(STATUS(flush_space(vp, read_cr3(), 0, 2)), 0);
        SHARED[1] = 1;
    }
    SYNC();
}

TLFS_PROGRAM_TEST(TL0895, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH, .call = call)

REGISTER_TLFS_TEST(TL0895, test,
                   "Remote flush completes while its target is stopped in a port intercept",
                   TLFS_SPEC_V6_0B, "9.1");
