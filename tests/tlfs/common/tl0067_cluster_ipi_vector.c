/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.5 requires a synthetic cluster IPI vector from 0x10 to 0xff. */
#include "tlfs/state.h"

static test_result_t test(void *context)
{
    (void)context;
    return tlfs_run_state(TLFS_IPI_VECTOR);
}

REGISTER_TLFS_TEST(TL0067, test, "Synthetic cluster IPI rejects vectors below 0x10",
                   TLFS_SPEC_V6_0B, "10.5");
