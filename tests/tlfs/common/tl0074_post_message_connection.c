/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.11 rejects HvPostMessage to an unknown connection ID. */
#include "tlfs/state.h"

static test_result_t test(void *context)
{
    (void)context;
    return tlfs_run_state(TLFS_POST_MESSAGE);
}

REGISTER_TLFS_TEST(TL0074, test, "HvPostMessage rejects an unknown connection ID",
                   TLFS_SPEC_V6_0B, "11.11");
