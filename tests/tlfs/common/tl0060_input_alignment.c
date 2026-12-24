/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.12 rejects an input GPA that is not 8 byte aligned. */
#include "tlfs/state.h"

static test_result_t test(void *context)
{
    (void)context;
    return tlfs_run_state(TLFS_INPUT_ALIGNMENT);
}

REGISTER_TLFS_TEST(TL0060, test, "Misaligned hypercall input GPA is rejected",
                   TLFS_SPEC_V6_0B, "3.12");
