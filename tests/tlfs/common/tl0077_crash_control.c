/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 4.3 reports the supported crash actions in the crash control MSR. */
#include "tlfs/state.h"

static test_result_t test(void *context)
{
    (void)context;
    return tlfs_run_state(TLFS_CRASH_CONTROL);
}

REGISTER_TLFS_TEST(TL0077, test, "Crash control MSR reports CrashNotify", TLFS_SPEC_V6_0B, "4.3");
