/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.12 rejects an input GPA outside the bounds of the GPA space. */
#include "tlfs/state.h"

static test_result_t test(void *context)
{
    (void)context;
    return tlfs_run_state(TLFS_INPUT_GPA_RANGE);
}

REGISTER_TLFS_TEST(TL0062, test, "Hypercall input GPA beyond the GPA space is rejected",
                   TLFS_SPEC_V6_0B, "3.12");
