/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.5 rejects a VP set format other than sparse and all. */
#include "tlfs/state.h"

static test_result_t test(void *context)
{
    (void)context;
    return tlfs_run_state(TLFS_IPI_EX_FORMAT);
}

REGISTER_TLFS_TEST(TL0071, test, "VP set IPI rejects an undefined set format",
                   TLFS_SPEC_V6_0B, "10.5");
