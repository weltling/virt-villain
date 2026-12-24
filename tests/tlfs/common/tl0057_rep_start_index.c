/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.12 rejects a rep start index that is not less than the rep count. */
#include "tlfs/state.h"

static test_result_t test(void *context)
{
    (void)context;
    return tlfs_run_state(TLFS_INPUT_START_INDEX);
}

REGISTER_TLFS_TEST(TL0057, test, "Rep start index must be below the rep count",
                   TLFS_SPEC_V6_0B, "3.12");
