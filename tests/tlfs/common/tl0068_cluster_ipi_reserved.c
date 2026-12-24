/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.5 rejects reserved bits in the synthetic cluster IPI input. */
#include "tlfs/state.h"

static test_result_t test(void *context)
{
    (void)context;
    return tlfs_run_state(TLFS_IPI_RESERVED);
}

REGISTER_TLFS_TEST(TL0068, test, "Synthetic cluster IPI rejects reserved input bytes",
                   TLFS_SPEC_V6_0B, "10.5");
