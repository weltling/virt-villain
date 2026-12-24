/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.5 sends HvSendSyntheticClusterIpiEx to every VP of the partition. */
#include "tlfs/state.h"

static test_result_t test(void *context)
{
    (void)context;
    return tlfs_run_state(TLFS_IPI_EX_ALL);
}

REGISTER_TLFS_TEST(TL0070, test, "All VPs set IPI reaches every VP", TLFS_SPEC_V6_0B, "10.5");
