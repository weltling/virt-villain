/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.5 wakes an idle VP for an interrupt even when the interrupt is masked. */
#include "tlfs/state.h"

static test_result_t test(void *context)
{
    (void)context;
    return tlfs_run_state(TLFS_GUEST_IDLE);
}

REGISTER_TLFS_TEST(TL0079, test, "Guest idle MSR read sleeps until a masked interrupt arrives",
                   TLFS_SPEC_V6_0B, "7.5");
