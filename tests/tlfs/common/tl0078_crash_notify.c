/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 4.3 makes the crash parameters available to the root after CrashNotify. */
#include "tlfs/state.h"

static test_result_t test(void *context)
{
    (void)context;
    return tlfs_run_state(TLFS_CRASH_NOTIFY);
}

REGISTER_TLFS_TEST(TL0078, test, "CrashNotify passes the crash parameters to the parent",
                   TLFS_SPEC_V6_0B, "4.3");
