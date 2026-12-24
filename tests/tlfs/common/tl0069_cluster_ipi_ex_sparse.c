/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.5 sends HvSendSyntheticClusterIpiEx only to the VPs of a sparse set. */
#include "tlfs/state.h"

static test_result_t test(void *context)
{
    (void)context;
    return tlfs_run_state(TLFS_IPI_EX_SPARSE);
}

REGISTER_TLFS_TEST(TL0069, test, "Sparse VP set IPI reaches only the listed VP",
                   TLFS_SPEC_V6_0B, "10.5");
