/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.12 rejects an input parameter list that spans pages. */
#include "tlfs/state.h"

static test_result_t test(void *context)
{
    (void)context;
    return tlfs_run_state(TLFS_INPUT_PAGE_SPAN);
}

REGISTER_TLFS_TEST(TL0061, test, "Hypercall input list must not span pages",
                   TLFS_SPEC_V6_0B, "3.12");
