/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 completes the flush before HvFlushVirtualAddressSpaceEx returns. */
#include "tlfs/state.h"

static test_result_t test(void *context)
{
    (void)context;
    return tlfs_run_state(TLFS_FLUSH_SPACE_EX);
}

REGISTER_TLFS_TEST(TL0072, test, "Sparse set address space flush makes new mappings visible",
                   TLFS_SPEC_V6_0B, "9.4");
