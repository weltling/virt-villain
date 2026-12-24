/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.12 rejects a zero rep count on a rep hypercall. */
#include "tlfs/state.h"

static test_result_t test(void *context)
{
    (void)context;
    return tlfs_run_state(TLFS_INPUT_ZERO_REPS);
}

REGISTER_TLFS_TEST(TL0056, test, "Rep hypercall rejects a zero rep count", TLFS_SPEC_V6_0B, "3.12");
