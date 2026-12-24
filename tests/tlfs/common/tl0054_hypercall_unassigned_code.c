/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.12 returns HV_STATUS_INVALID_HYPERCALL_CODE for an unknown call code. */
#include "tlfs/state.h"

static test_result_t test(void *context)
{
    (void)context;
    return tlfs_run_state(TLFS_INPUT_CODE);
}

REGISTER_TLFS_TEST(TL0054, test, "Unassigned hypercall code is rejected", TLFS_SPEC_V6_0B, "3.12");
