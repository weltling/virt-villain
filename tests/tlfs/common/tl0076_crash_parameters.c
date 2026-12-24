/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 4.3 preserves the contents of the guest crash parameter MSRs. */
#include "tlfs/state.h"

static test_result_t test(void *context)
{
    (void)context;
    return tlfs_run_state(TLFS_CRASH_PARAMETERS);
}

REGISTER_TLFS_TEST(TL0076, test, "Crash parameter MSRs keep written values",
                   TLFS_SPEC_V6_0B, "4.3");
