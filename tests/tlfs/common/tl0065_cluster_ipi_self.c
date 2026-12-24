/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.5 sends a fixed interrupt to each VP in the processor mask. */
#include "tlfs/state.h"

static test_result_t test(void *context)
{
    (void)context;
    return tlfs_run_state(TLFS_IPI_SELF);
}

REGISTER_TLFS_TEST(TL0065, test, "Synthetic cluster IPI reaches the calling VP",
                   TLFS_SPEC_V6_0B, "10.5");
