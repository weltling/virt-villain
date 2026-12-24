/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.7 rejects a variable header size for a call without a variable header. */
#include "tlfs/state.h"

static test_result_t test(void *context)
{
    (void)context;
    return tlfs_run_state(TLFS_INPUT_VARIABLE_HEADER);
}

REGISTER_TLFS_TEST(TL0059, test, "Fixed header hypercall rejects a variable header size",
                   TLFS_SPEC_V6_0B, "3.7");
