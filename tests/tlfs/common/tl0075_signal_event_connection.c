/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.11 rejects HvSignalEvent to an unknown connection ID. */
#include "tlfs/state.h"

static test_result_t test(void *context)
{
    (void)context;
    return tlfs_run_state(TLFS_SIGNAL_EVENT);
}

REGISTER_TLFS_TEST(TL0075, test, "HvSignalEvent rejects an unknown connection ID",
                   TLFS_SPEC_V6_0B, "11.11");
