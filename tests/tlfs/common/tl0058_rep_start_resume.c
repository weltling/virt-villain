/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.8 counts completed reps from the start of the list for any start index. */
#include "tlfs/state.h"

static test_result_t test(void *context)
{
    (void)context;
    return tlfs_run_state(TLFS_INPUT_RESUME);
}

REGISTER_TLFS_TEST(TL0058, test, "Resumed rep hypercall reports the total completed reps",
                   TLFS_SPEC_V6_0B, "3.8");
